// UserListModel header
//
// Backs the "User Management" tab. Exposed to QML under two context property
// names pointing at the same instance: "userModel" (for the TableView/ListView
// model) and "userController" (for the Add/Edit/Remove dialogs' invokable calls).
#pragma once

#include "DbManager.h"
#include <QAbstractListModel>
#include <QVector>

class UserListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)

public:
    enum Roles {
        UsernameRole = Qt::UserRole + 1,
        FullNameRole,
        EmailRole,
        AuthEnabledRole
    };

    explicit UserListModel(const QString &dbPath, QObject *parent = nullptr);

    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    int count() const { return m_users.size(); }

    Q_INVOKABLE bool addUser(const QString &username, const QString &fullName, const QString &email,
                              const QString &password, bool authEnabled);
    Q_INVOKABLE bool updateUser(const QString &username, const QString &fullName, const QString &email,
                                 const QString &password, bool authEnabled);
    Q_INVOKABLE bool removeUser(const QString &username);

    /// Returns the row index for a username, or -1 if not found (used by QML to pre-fill the edit dialog).
    Q_INVOKABLE int indexOfUsername(const QString &username) const;

    /// Exposes DbManager's credential check so other subsystems (e.g. the FTP
    /// server) can authenticate against the same account database used here.
    bool authenticate(const QString &username, const QString &password);

signals:
    void countChanged();
    void userOperationFailed(const QString &message);

private:
    void reload();

    DbManager m_db;
    QVector<UserRecord> m_users;
};
