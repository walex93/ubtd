#include "obexd.h"
#include "obexagent.h"

#include <QDBusReply>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

Obexd::Obexd(QObject *parent) :
    QAbstractListModel(parent),
    m_dbus(QDBusConnection::sessionBus()),
    m_manager("org.bluez.obex", "/org/bluez/obex", "org.bluez.obex.AgentManager1", m_dbus)
{
    m_agent = new ObexAgent(this);

    QDBusReply<void> reply = m_manager.call("RegisterAgent", QVariant::fromValue(QDBusObjectPath(DBUS_ADAPTER_AGENT_PATH)));
    if (!reply.isValid())
        qWarning() << "Error registering agent:" << reply.error();

    connect(m_agent, &ObexAgent::authorized, this, &Obexd::newTransfer);

    QDir dir(QStandardPaths::writableLocation(QStandardPaths::CacheLocation));
    foreach (const QFileInfo &fileInfo, dir.entryInfoList(QDir::Files)) {
        Transfer* t = new Transfer("/completed", fileInfo.absoluteFilePath(), this);
        m_transfers.append(t);
    }
}

int Obexd::rowCount(const QModelIndex &parent) const
{
    Q_UNUSED(parent);
    return m_transfers.count();
}

QVariant Obexd::data(const QModelIndex &index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= m_transfers.count())
        return QVariant();

    switch (role) {
    case RoleFilename:
        return m_transfers.at(index.row())->filename();
    case RoleFilePath:
        return m_transfers.at(index.row())->filePath();
    case RoleSize:
        return m_transfers.at(index.row())->total();
    case RoleTransferred:
        return m_transfers.at(index.row())->transferred();
    case RoleStatus:
        return m_transfers.at(index.row())->status();
    case RoleDate:
        return QFileInfo(m_transfers.at(index.row())->filePath() + "/" + m_transfers.at(index.row())->filename()).lastModified();
    }
    return QVariant();
}

QHash<int, QByteArray> Obexd::roleNames() const
{
    QHash<int, QByteArray> roles;
    roles.insert(RoleFilename, "filename");
    roles.insert(RoleFilePath, "filePath");
    roles.insert(RoleSize, "size");
    roles.insert(RoleTransferred, "transferred");
    roles.insert(RoleStatus, "status");
    roles.insert(RoleDate, "date");
    return roles;
}

void Obexd::deleteFile(int index)
{
    if (index < 0 || index >= m_transfers.count())
        return;
    beginRemoveRows(QModelIndex(), index, index);
    Transfer* t = m_transfers.takeAt(index);
    QFile f(t->filePath() + "/" + t->filename());
    f.remove();
    t->deleteLater();
    endRemoveRows();
}

void Obexd::newTransfer(const QString &path)
{
    QString targetPath = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
    QDir().mkpath(targetPath);

    Transfer *t = new Transfer(path, targetPath, this);
    m_pendingTransfers.insert(path, t);
    emit incomingTransferRequest(path, t->filename(), t->total());
}

void Obexd::acceptTransfer(const QString &path)
{
    Transfer *t = m_pendingTransfers.take(path);
    if (!t)
        return;

    connect(t, &Transfer::totalChanged, this, &Obexd::transferProgress);
    connect(t, &Transfer::transferredChanged, this, &Obexd::transferProgress);
    connect(t, &Transfer::statusChanged, this, &Obexd::transferStatusChanged);

    beginInsertRows(QModelIndex(), 0, 0);
    m_transfers.prepend(t);
    endInsertRows();

    m_agent->accept(path, t->filePath() + "/" + t->filename());
}

void Obexd::rejectTransfer(const QString &path)
{
    Transfer *t = m_pendingTransfers.take(path);
    if (t)
        t->deleteLater();
    m_agent->reject(path);
}

void Obexd::transferProgress()
{
    Transfer *t = qobject_cast<Transfer*>(sender());
    int row = m_transfers.indexOf(t);
    if (row < 0) return;
    QModelIndex idx = index(row);
    emit dataChanged(idx, idx, QVector<int>() << RoleTransferred << RoleSize);
}

void Obexd::transferStatusChanged()
{
    Transfer *t = qobject_cast<Transfer*>(sender());
    if (!t) return;
    if (t->status() == Transfer::StatusComplete) {
        QString dlDir = QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
        if (!dlDir.isEmpty()) {
            QDir().mkpath(dlDir);
            QString dst = dlDir + "/" + t->filename();
            QFile::remove(dst);
            QFile::copy(t->filePath() + "/" + t->filename(), dst);
            qDebug() << "Copied received file to:" << dst;
        }
    }
    int row = m_transfers.indexOf(t);
    if (row < 0) return;
    QModelIndex idx = index(row);
    emit dataChanged(idx, idx, QVector<int>() << RoleStatus);
}
