// UserListModel implementation
#include "UserListModel.h"

UserListModel::UserListModel(const QString &dbPath, QObject *parent)
    : QAbstractListModel(parent), m_db(dbPath)
{
    reload();
}

void UserListModel::reload()
{
    beginResetModel();
    m_users = m_db.allUsers();
    endResetModel();
    emit countChanged();
}

int UserListModel::rowCount(const QModelIndex &parent) const
{
    if (parent.isValid())
        return 0;
    return m_users.size();
}

QVariant UserListModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_users.size())
        return QVariant();

    const UserRecord &u = m_users.at(index.row());
    switch (role) {
    case UsernameRole:    return u.username;
    case FullNameRole:    return u.fullName;
    case EmailRole:       return u.email;
    case AuthEnabledRole: return u.authEnabled;
    default:              return QVariant();
    }
}

QHash<int, QByteArray> UserListModel::roleNames() const
{
    return {
        { UsernameRole,    "username" },
        { FullNameRole,    "fullName" },
        { EmailRole,       "email" },
        { AuthEnabledRole, "authEnabled" }
    };
}

bool UserListModel::addUser(const QString &username, const QString &fullName, const QString &email,
                             const QString &password, bool authEnabled)
{
    if (username.trimmed().isEmpty()) {
        emit userOperationFailed("Username cannot be empty.");
        return false;
    }
    if (!m_db.isUsernameAvailable(username)) {
        emit userOperationFailed("Username \"" + username + "\" already exists.");
        return false;
    }

    bool ok = m_db.addUser(username, fullName, email, password, authEnabled);
    if (ok)
        reload();
    else
        emit userOperationFailed("Could not add user \"" + username + "\".");
    return ok;
}

bool UserListModel::updateUser(const QString &username, const QString &fullName, const QString &email,
                                const QString &password, bool authEnabled)
{
    bool ok = m_db.updateUser(username, fullName, email, password, authEnabled);
    if (ok)
        reload();
    else
        emit userOperationFailed("Could not update user \"" + username + "\".");
    return ok;
}

bool UserListModel::removeUser(const QString &username)
{
    bool ok = m_db.removeUser(username);
    if (ok)
        reload();
    else
        emit userOperationFailed("Could not remove user \"" + username + "\".");
    return ok;
}

int UserListModel::indexOfUsername(const QString &username) const
{
    for (int i = 0; i < m_users.size(); ++i) {
        if (m_users.at(i).username == username)
            return i;
    }
    return -1;
}

bool UserListModel::authenticate(const QString &username, const QString &password)
{
    return m_db.authenticate(username, password);
}
