// DbManager header
// Owns the SQLite connection and provides simple CRUD for the "users" table.
// Phase 3: passwords are hashed with Argon2id (memory-hard, the modern
// recommended choice alongside bcrypt per the SSS). Accounts created under
// Phase 1/2 with the old salted-SHA-256 placeholder are transparently
// re-hashed to Argon2id the next time they successfully authenticate.
#pragma once

#include <QSqlDatabase>
#include <QString>
#include <QVector>

struct UserRecord
{
    QString username;
    QString fullName;
    QString email;
    bool authEnabled = false;
};

class DbManager
{
public:
    explicit DbManager(const QString &path);

    bool isOpen() const;
    bool isUsernameAvailable(const QString &username);

    /// Creates the "users" table if it doesn't already exist.
    bool ensureSchema();

    bool addUser(const QString &username, const QString &fullName, const QString &email,
                 const QString &password, bool authEnabled);

    /// If password is empty, the existing stored password hash is left unchanged.
    bool updateUser(const QString &username, const QString &fullName, const QString &email,
                     const QString &password, bool authEnabled);

    bool removeUser(const QString &username);

    QVector<UserRecord> allUsers();

    /// Validates credentials for FTP (and future HTTP auth) logins.
    /// Returns false if the username doesn't exist, the password is wrong,
    /// or the account's "Authentication Enabled" switch is off.
    bool authenticate(const QString &username, const QString &password);

private:
    static QString hashPassword(const QString &password);
    static bool verifyPassword(const QString &password, const QString &storedHash);
    static bool looksLikeArgon2(const QString &hash);
    static bool legacySha256Matches(const QString &password, const QString &storedHash);

    QSqlDatabase db;
};
