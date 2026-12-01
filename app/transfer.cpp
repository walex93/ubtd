#include "transfer.h"

#include <QDBusInterface>
#include <QDBusReply>
#include <QDateTime>
#include <QDebug>
#include <QFile>
#include <QFileInfo>
#include <QTimer>
#include <QVariantMap>

Transfer::Transfer(const QString &path, const QString &filePath, QObject *parent) :
    QObject(parent),
    m_iface(nullptr),
    m_path(path),
    m_filePath(filePath),
    m_total(0),
    m_transferred(0),
    m_status(Status::StatusQueued)
{
    if (path == "/completed") {
        QFileInfo fi(filePath);
        m_filePath = fi.absolutePath();
        m_filename = fi.fileName();
        m_total = fi.size();
        m_transferred = m_total;
        m_status = StatusComplete;
        return;
    }

    QDBusInterface propsIface("org.bluez.obex", path, "org.freedesktop.DBus.Properties", QDBusConnection::sessionBus());
    QDBusReply<QVariantMap> allProps = propsIface.call("GetAll", "org.bluez.obex.Transfer1");
    if (allProps.isValid()) {
        QVariantMap p = allProps.value();
        QString rawName = p.value("Name").toString();
        m_filename = QFileInfo(rawName).fileName();
        m_total = p.value("Size").toULongLong();
        m_transferred = p.value("Transferred").toULongLong();
        QString st = p.value("Status").toString();
        if (!st.isEmpty()) {
            m_status = statusStringToStatus(st);
        }
    } else {
        qWarning() << "Failed GetAll on Transfer1:" << path << allProps.error().message();
    }

    if (m_filename.isEmpty()) {
        m_filename = QString("bt_file_%1").arg(QDateTime::currentDateTime().toString("yyyyMMdd_hhmmss"));
    }

    qDebug() << "Incoming OBEX transfer:" << path << "file:" << m_filename << "size:" << m_total;

    QDBusConnection::sessionBus().connect(
        "org.bluez.obex",
        path,
        "org.freedesktop.DBus.Properties",
        "PropertiesChanged",
        this,
        SLOT(propertiesChanged(QString, QVariantMap, QStringList)));

    QTimer *pollTimer = new QTimer(this);
    pollTimer->setInterval(400);
    connect(pollTimer, &QTimer::timeout, this, [this, pollTimer]() {
        if (m_status == StatusComplete || m_status == StatusError) {
            pollTimer->stop();
            pollTimer->deleteLater();
            return;
        }
        QDBusInterface pIface("org.bluez.obex", m_path, "org.freedesktop.DBus.Properties", QDBusConnection::sessionBus());
        QDBusReply<QVariantMap> reply = pIface.call("GetAll", "org.bluez.obex.Transfer1");
        if (!reply.isValid()) {
            QFileInfo fi(m_filePath + "/" + m_filename);
            if (fi.exists() && fi.size() > 0) {
                m_total = fi.size();
                m_transferred = m_total;
                m_status = StatusComplete;
                emit totalChanged();
                emit transferredChanged();
                emit statusChanged();
            } else {
                m_status = StatusError;
                emit statusChanged();
            }
            pollTimer->stop();
            pollTimer->deleteLater();
            return;
        }
        QVariantMap p = reply.value();
        if (p.contains("Size") && m_total != p.value("Size").toLongLong()) {
            m_total = p.value("Size").toLongLong();
            emit totalChanged();
        }
        if (p.contains("Transferred") && m_transferred != p.value("Transferred").toLongLong()) {
            m_transferred = p.value("Transferred").toLongLong();
            emit transferredChanged();
        }
        if (p.contains("Status")) {
            Status next = statusStringToStatus(p.value("Status").toString());
            if (next != m_status) {
                m_status = next;
                if (m_status == StatusComplete && m_total > 0) {
                    m_transferred = m_total;
                    emit transferredChanged();
                }
                emit statusChanged();
            }
        }
    });
    pollTimer->start();
}

QString Transfer::path() const { return m_path; }

void Transfer::move(const QString &newFilePath)
{
    QFile f(m_filePath + "/" + m_filename);
    if (!f.copy(newFilePath + "/" + m_filename)) {
        qWarning() << "Copy file failed. Destination:" << newFilePath + "/" + m_filename;
        return;
    }
    f.remove();
    m_filePath = newFilePath;
    emit filePathChanged();
}

QString Transfer::filename() const { return m_filename; }
QString Transfer::filePath() const { return m_filePath; }
quint64 Transfer::total() const { return m_total; }
quint64 Transfer::transferred() const { return m_transferred; }
Transfer::Status Transfer::status() const { return m_status; }

QVariant Transfer::fetchProperty(const QString &propertyName) const
{
    QDBusInterface ff("org.bluez.obex", m_path, "org.freedesktop.DBus.Properties");
    QDBusMessage m = ff.call("Get", "org.bluez.obex.Transfer1", propertyName);
    if (m.type() != QDBusMessage::ErrorMessage && m.arguments().count() == 1) {
        return m.arguments().first().value<QDBusVariant>().variant();
    }
    return QVariant();
}

Transfer::Status Transfer::statusStringToStatus(const QString &statusString)
{
    if (statusString == "queued") return StatusQueued;
    if (statusString == "active") return StatusActive;
    if (statusString == "suspended") return StatusSuspended;
    if (statusString == "complete") return StatusComplete;
    return StatusError;
}

void Transfer::propertiesChanged(const QString &interface, const QVariantMap &changedProperties, const QStringList &invalidatedProperties)
{
    Q_UNUSED(invalidatedProperties);
    if (interface != "org.bluez.obex.Transfer1") return;

    if (changedProperties.contains("Size")) {
        m_total = changedProperties.value("Size").toLongLong();
        emit totalChanged();
    }
    if (changedProperties.contains("Transferred")) {
        m_transferred = changedProperties.value("Transferred").toLongLong();
        emit transferredChanged();
    }
    if (changedProperties.contains("Status")) {
        m_status = statusStringToStatus(changedProperties.value("Status").toString());
        if (m_status == StatusComplete && m_total > 0) {
            m_transferred = m_total;
            emit transferredChanged();
        }
        emit statusChanged();
    }
}
