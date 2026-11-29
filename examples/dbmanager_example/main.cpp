// main.cpp - DbManager library example
//
// Demonstrates the full account-management API: create the SQLite-backed
// store, add/update/remove users, list them, and authenticate (which is
// backed by Argon2id password hashing under the hood - see the
// TLS_Implementation_Guide / User Manual for the hashing details).

#include <DbManager.h>
#include <QCoreApplication>
#include <QDebug>
#include <QDir>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    QString dbPath = QDir::currentPath() + "/example_users.db";
    QFile::remove(dbPath); // start clean each run, so this example is repeatable

    DbManager db(dbPath);
    if (!db.isOpen()) {
        qCritical() << "Could not open database at" << dbPath;
        return 1;
    }
    qInfo() << "Opened database at" << dbPath;

    // --- Create accounts ---
    db.addUser("alice", "Alice Johnson", "alice@example.com", "correct-horse-battery", /*authEnabled=*/true);
    db.addUser("bob", "Bob Smith", "bob@example.com", "hunter2", /*authEnabled=*/false); // disabled on purpose

    qInfo() << "\n--- All users ---";
    for (const UserRecord &u : db.allUsers())
        qInfo().noquote() << QString("  %1  (%2)  auth=%3").arg(u.username, u.fullName).arg(u.authEnabled);

    // --- Authenticate: correct credentials, enabled account -> succeeds ---
    bool ok1 = db.authenticate("alice", "correct-horse-battery");
    qInfo() << "\nauthenticate(alice, correct password)   ->" << ok1 << "(expect true)";

    // --- Authenticate: wrong password -> fails ---
    bool ok2 = db.authenticate("alice", "wrong-password");
    qInfo() << "authenticate(alice, wrong password)     ->" << ok2 << "(expect false)";

    // --- Authenticate: correct password, but account disabled -> fails ---
    bool ok3 = db.authenticate("bob", "hunter2");
    qInfo() << "authenticate(bob, correct but disabled) ->" << ok3 << "(expect false)";

    // --- Update and remove ---
    db.updateUser("alice", "Alice B. Johnson", "alice.b@example.com", "" /* keep existing password */, true);
    qInfo() << "\nupdated alice's full name to:" << db.allUsers().first().fullName;

    db.removeUser("bob");
    qInfo() << "removed bob; remaining user count:" << db.allUsers().size() << "(expect 1)";

    bool allExpected = (ok1 == true) && (ok2 == false) && (ok3 == false) && (db.allUsers().size() == 1);
    qInfo() << "\nResult:" << (allExpected ? "ALL CHECKS PASSED" : "UNEXPECTED RESULT");
    return allExpected ? 0 : 1;
}
