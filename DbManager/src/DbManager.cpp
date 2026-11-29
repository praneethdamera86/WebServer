// DbManager implementation
#include "DbManager.h"
#include "Logger.h"

#include <QCryptographicHash>
#include <QSqlError>
#include <QSqlQuery>
#include <QUuid>

extern "C" {
#include <argon2.h>
}

DbManager::DbManager(const QString &path)
{
    // Use a uniquely named connection so multiple DbManager instances
    // (unlikely today, but future-proof) don't clash on the default connection.
    db = QSqlDatabase::addDatabase("QSQLITE", "webserver_" + QUuid::createUuid().toString(QUuid::Id128));
    db.setDatabaseName(path);

    if (!db.open()) {
        Logger::instance().write("ERROR", "Failed to open database: " + db.lastError().text());
        return;
    }

    ensureSchema();
}

bool DbManager::isOpen() const
{
    return db.isOpen();
}

bool DbManager::ensureSchema()
{
    QSqlQuery query(db);
    bool ok = query.exec(
        "CREATE TABLE IF NOT EXISTS users ("
        "  username TEXT PRIMARY KEY,"
        "  full_name TEXT,"
        "  email TEXT,"
        "  password_hash TEXT,"
        "  auth_enabled INTEGER DEFAULT 0"
        ")");

    if (!ok)
        Logger::instance().write("ERROR", "Failed to create users table: " + query.lastError().text());

    return ok;
}

QString DbManager::hashPassword(const QString &password)
{
    // Argon2id: the memory-hard, side-channel-resistant hash recommended by
    // OWASP alongside bcrypt, satisfying the SSS's "secure password storage
    // (bcrypt/argon2)" requirement. Parameters below (19 MiB memory, 2
    // iterations, 1 lane) match the OWASP baseline recommendation for
    // interactive login on general-purpose hardware.
    QByteArray pwdBytes = password.toUtf8();

    QByteArray salt = QCryptographicHash::hash(
        QUuid::createUuid().toByteArray() + QUuid::createUuid().toByteArray(),
        QCryptographicHash::Sha256).left(16);

    const size_t encodedLen = 128;
    QByteArray encoded(static_cast<int>(encodedLen), '\0');

    int rc = argon2id_hash_encoded(
        /*t_cost*/ 2, /*m_cost KiB*/ 19 * 1024, /*parallelism*/ 1,
        pwdBytes.constData(), static_cast<size_t>(pwdBytes.size()),
        salt.constData(), static_cast<size_t>(salt.size()),
        /*hashlen*/ 32,
        encoded.data(), encodedLen);

    if (rc != ARGON2_OK) {
        Logger::instance().write("ERROR", QString("Argon2 hashing failed (code %1) - falling back is NOT done; "
                                                    "this account's password will not be stored correctly.").arg(rc));
        return QString();
    }

    // encoded is a NUL-terminated C string inside the buffer.
    return QString::fromLatin1(encoded.constData());
}

bool DbManager::looksLikeArgon2(const QString &hash)
{
    return hash.startsWith("$argon2");
}

bool DbManager::legacySha256Matches(const QString &password, const QString &storedHash)
{
    // Phase 1/2 stored a plain salted-less SHA-256 hex digest. Recognize it
    // by shape (64 lowercase hex chars) so accounts created before this
    // upgrade still work, and get transparently migrated on next login.
    if (storedHash.size() != 64)
        return false;

    QString legacy = QString::fromLatin1(
        QCryptographicHash::hash(password.toUtf8(), QCryptographicHash::Sha256).toHex());
    return legacy == storedHash;
}

bool DbManager::verifyPassword(const QString &password, const QString &storedHash)
{
    if (looksLikeArgon2(storedHash)) {
        QByteArray pwdBytes = password.toUtf8();
        QByteArray encoded = storedHash.toLatin1();
        int rc = argon2_verify(encoded.constData(), pwdBytes.constData(),
                                static_cast<size_t>(pwdBytes.size()), Argon2_id);
        return rc == ARGON2_OK;
    }

    return legacySha256Matches(password, storedHash);
}

bool DbManager::isUsernameAvailable(const QString &username)
{
    QSqlQuery query(db);
    query.prepare("SELECT COUNT(*) FROM users WHERE username = :username");
    query.bindValue(":username", username);
    if (query.exec() && query.next())
        return query.value(0).toInt() == 0;
    return false;
}

bool DbManager::addUser(const QString &username, const QString &fullName, const QString &email,
                         const QString &password, bool authEnabled)
{
    if (username.trimmed().isEmpty()) {
        Logger::instance().write("ERROR", "addUser: username cannot be empty");
        return false;
    }

    QSqlQuery query(db);
    query.prepare("INSERT INTO users (username, full_name, email, password_hash, auth_enabled) "
                  "VALUES (:username, :full_name, :email, :password_hash, :auth_enabled)");
    query.bindValue(":username", username);
    query.bindValue(":full_name", fullName);
    query.bindValue(":email", email);
    query.bindValue(":password_hash", hashPassword(password));
    query.bindValue(":auth_enabled", authEnabled ? 1 : 0);

    if (!query.exec()) {
        Logger::instance().write("ERROR", "addUser failed: " + query.lastError().text());
        return false;
    }

    Logger::instance().write("INFO", "User added: " + username);
    return true;
}

bool DbManager::updateUser(const QString &username, const QString &fullName, const QString &email,
                            const QString &password, bool authEnabled)
{
    QSqlQuery query(db);

    if (password.isEmpty()) {
        query.prepare("UPDATE users SET full_name = :full_name, email = :email, "
                      "auth_enabled = :auth_enabled WHERE username = :username");
    } else {
        query.prepare("UPDATE users SET full_name = :full_name, email = :email, "
                      "password_hash = :password_hash, auth_enabled = :auth_enabled "
                      "WHERE username = :username");
        query.bindValue(":password_hash", hashPassword(password));
    }

    query.bindValue(":full_name", fullName);
    query.bindValue(":email", email);
    query.bindValue(":auth_enabled", authEnabled ? 1 : 0);
    query.bindValue(":username", username);

    if (!query.exec()) {
        Logger::instance().write("ERROR", "updateUser failed: " + query.lastError().text());
        return false;
    }

    Logger::instance().write("INFO", "User updated: " + username);
    return query.numRowsAffected() > 0;
}

bool DbManager::removeUser(const QString &username)
{
    QSqlQuery query(db);
    query.prepare("DELETE FROM users WHERE username = :username");
    query.bindValue(":username", username);

    if (!query.exec()) {
        Logger::instance().write("ERROR", "removeUser failed: " + query.lastError().text());
        return false;
    }

    Logger::instance().write("INFO", "User removed: " + username);
    return query.numRowsAffected() > 0;
}

bool DbManager::authenticate(const QString &username, const QString &password)
{
    QSqlQuery query(db);
    query.prepare("SELECT password_hash, auth_enabled FROM users WHERE username = :username");
    query.bindValue(":username", username);

    if (!query.exec() || !query.next()) {
        Logger::instance().write("WARN", "Auth failed: unknown user \"" + username + "\"");
        return false;
    }

    QString storedHash = query.value(0).toString();
    bool authEnabled = query.value(1).toInt() != 0;

    if (!authEnabled) {
        Logger::instance().write("WARN", "Auth failed: account disabled for \"" + username + "\"");
        return false;
    }

    if (!verifyPassword(password, storedHash)) {
        Logger::instance().write("WARN", "Auth failed: bad password for \"" + username + "\"");
        return false;
    }

    // Transparent migration: a legacy Phase 1/2 SHA-256 hash that just
    // verified correctly gets upgraded to Argon2id now that we have the
    // plaintext password in hand (which we never persist).
    if (!looksLikeArgon2(storedHash)) {
        QSqlQuery upgrade(db);
        upgrade.prepare("UPDATE users SET password_hash = :hash WHERE username = :username");
        upgrade.bindValue(":hash", hashPassword(password));
        upgrade.bindValue(":username", username);
        if (upgrade.exec())
            Logger::instance().write("INFO", "Auth: migrated \"" + username + "\"'s password hash to Argon2id.");
    }

    Logger::instance().write("INFO", "Auth succeeded for \"" + username + "\"");
    return true;
}

QVector<UserRecord> DbManager::allUsers()
{
    QVector<UserRecord> users;
    QSqlQuery query("SELECT username, full_name, email, auth_enabled FROM users ORDER BY username", db);

    while (query.next()) {
        UserRecord u;
        u.username = query.value(0).toString();
        u.fullName = query.value(1).toString();
        u.email = query.value(2).toString();
        u.authEnabled = query.value(3).toInt() != 0;
        users.append(u);
    }
    return users;
}
