#include "bttransfer.h"

#include <QDebug>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTimer>
#include <QDBusConnection>
#include <QDBusInterface>
#include <QDBusMessage>
#include <QDBusReply>
#include <QVariantMap>

BtTransfer::BtTransfer(QObject *parent) :
    QObject(parent),
    m_progress(0.0),
    m_finished(false),
    m_error(false),
    m_totalFiles(0),
    m_currentFileIndex(0),
    m_transferSize(0),
    m_busy(false)
{
    refreshDevices();
}

qreal BtTransfer::progress() const { return m_progress; }
bool BtTransfer::finished() const { return m_finished; }
bool BtTransfer::error() const { return m_error; }
QString BtTransfer::errorCode() const { return m_errorCode; }
QString BtTransfer::errorMessage() const { return m_errorMessage; }
QString BtTransfer::currentFile() const { return m_currentFile; }
int BtTransfer::totalFiles() const { return m_totalFiles; }
int BtTransfer::currentFileIndex() const { return m_currentFileIndex; }
QVariantList BtTransfer::pairedDevices() const { return m_pairedDevices; }

void BtTransfer::refreshDevices()
{
    QVariantList list;
    QDBusConnection sysBus = QDBusConnection::systemBus();
    if (!sysBus.isConnected()) {
        qWarning() << "System D-Bus not connected";
        return;
    }

    QDBusInterface introspectIface("org.bluez", "/org/bluez/hci0", "org.freedesktop.DBus.Introspectable", sysBus);
    QDBusReply<QString> xmlReply = introspectIface.call("Introspect");
    if (!xmlReply.isValid()) {
        qWarning() << "Failed Introspect /org/bluez/hci0:" << xmlReply.error().message();
        return;
    }

    QString xml = xmlReply.value();
    QRegularExpression re("<node name=\"([^\"]+)\"");
    QRegularExpressionMatchIterator it = re.globalMatch(xml);
    while (it.hasNext()) {
        QRegularExpressionMatch m = it.next();
        QString nodeName = m.captured(1);
        if (!nodeName.startsWith("dev_")) {
            continue;
        }
        QString devPath = "/org/bluez/hci0/" + nodeName;
        QDBusInterface propsIface("org.bluez", devPath, "org.freedesktop.DBus.Properties", sysBus);
        QDBusReply<QVariantMap> propsReply = propsIface.call("GetAll", "org.bluez.Device1");
        if (!propsReply.isValid()) {
            continue;
        }
        QVariantMap props = propsReply.value();
        QString addr = props.value("Address").toString();
        QString name = props.value("Alias").toString();
        if (name.isEmpty()) name = props.value("Name").toString();
        if (name.isEmpty()) name = addr;
        if (!addr.isEmpty()) {
            QVariantMap entry;
            entry["name"] = name;
            entry["address"] = addr;
            entry["paired"] = props.value("Paired").toBool();
            list.append(entry);
        }
    }

    m_pairedDevices = list;
    emit pairedDevicesChanged();
}

void BtTransfer::sendFile(const QString &address, const QString &fileName)
{
    qDebug() << "Queuing OBEX send:" << address << fileName;
    if (!m_busy) {
        m_queue.clear();
        m_totalFiles = 0;
        m_currentFileIndex = 0;
    }
    m_finished = false;
    m_error = false;
    m_errorCode.clear();
    m_errorMessage.clear();
    emit finishedChanged();
    emit errorChanged();

    m_queue.append(qMakePair(address, fileName));
    m_totalFiles++;
    emit queueChanged();

    processQueue();
}

void BtTransfer::processQueue()
{
    if (m_busy || m_queue.isEmpty()) return;

    m_busy = true;
    m_progress = 0.0;
    m_transferSize = 0;
    m_transferPath.clear();
    m_currentFileIndex = m_totalFiles - m_queue.size() + 1;
    emit queueChanged();

    QPair<QString, QString> item = m_queue.first();
    m_currentFile = item.second;
    emit progressChanged();

    startObexTransfer(item.first, item.second);
}

void BtTransfer::startObexTransfer(const QString &address, const QString &filePath)
{
    removeObexSession();

    QFileInfo fi(filePath);
    if (!fi.exists() || !fi.isReadable()) {
        failCurrentTransfer("not_readable", fi.fileName());
        return;
    }

    QDBusConnection sessionBus = QDBusConnection::sessionBus();
    if (!sessionBus.isConnected()) {
        failCurrentTransfer("dbus_error", "Session D-Bus not connected");
        return;
    }

    QVariantMap args;
    args.insert("Target", QString("opp"));

    QDBusMessage createMsg = QDBusMessage::createMethodCall(
        "org.bluez.obex", "/org/bluez/obex", "org.bluez.obex.Client1", "CreateSession");
    createMsg << address << args;

    QDBusReply<QDBusObjectPath> sessionReply = sessionBus.call(createMsg, QDBus::Block, 25000);
    if (!sessionReply.isValid()) {
        failCurrentTransfer("session_failed", sessionReply.error().message());
        return;
    }

    m_sessionPath = sessionReply.value();
    qDebug() << "Created OBEX session:" << m_sessionPath.path();

    QDBusMessage sendMsg = QDBusMessage::createMethodCall(
        "org.bluez.obex", m_sessionPath.path(), "org.bluez.obex.ObjectPush1", "SendFile");
    sendMsg << fi.absoluteFilePath();

    QDBusMessage res = sessionBus.call(sendMsg, QDBus::Block, 25000);
    if (res.type() == QDBusMessage::ErrorMessage) {
        failCurrentTransfer("send_failed", res.errorMessage());
        return;
    }
    if (res.arguments().isEmpty()) {
        failCurrentTransfer("send_failed", "Empty transfer path");
        return;
    }

    QDBusObjectPath trPath = res.arguments().first().value<QDBusObjectPath>();
    m_transferPath = trPath.path();
    qDebug() << "OBEX transfer started:" << m_transferPath;

    sessionBus.connect(
        "org.bluez.obex",
        m_transferPath,
        "org.freedesktop.DBus.Properties",
        "PropertiesChanged",
        this,
        SLOT(onTransferPropsChanged(QString, QVariantMap, QStringList)));

    QString trackedPath = m_transferPath;
    QTimer *pollTimer = new QTimer(this);
    pollTimer->setInterval(400);
    connect(pollTimer, &QTimer::timeout, this, [this, pollTimer, trackedPath]() {
        if (!m_busy || m_transferPath != trackedPath) {
            pollTimer->stop();
            pollTimer->deleteLater();
            return;
        }
        QDBusInterface propsIface("org.bluez.obex", trackedPath, "org.freedesktop.DBus.Properties", QDBusConnection::sessionBus());
        QDBusReply<QVariantMap> allProps = propsIface.call("GetAll", "org.bluez.obex.Transfer1");
        if (!allProps.isValid()) {
            pollTimer->stop();
            pollTimer->deleteLater();
            if (m_progress >= 0.99) {
                m_progress = 1.0;
                emit progressChanged();
                completeCurrentTransfer();
            } else {
                failCurrentTransfer("rejected", QString());
            }
            return;
        }
        QVariantMap p = allProps.value();
        if (p.contains("Size")) m_transferSize = p.value("Size").toULongLong();
        if (p.contains("Transferred") && m_transferSize > 0) {
            m_progress = qMin<qreal>(1.0, qreal(p.value("Transferred").toULongLong()) / qreal(m_transferSize));
            emit progressChanged();
        }
        QString st = p.value("Status").toString();
        if (st == "complete") {
            pollTimer->stop();
            pollTimer->deleteLater();
            m_progress = 1.0;
            emit progressChanged();
            completeCurrentTransfer();
        } else if (st == "error") {
            pollTimer->stop();
            pollTimer->deleteLater();
            failCurrentTransfer("rejected", QString());
        }
    });
    pollTimer->start();
}

void BtTransfer::onTransferPropsChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated)
{
    Q_UNUSED(invalidated);
    if (interface != "org.bluez.obex.Transfer1") return;

    if (changed.contains("Size")) m_transferSize = changed.value("Size").toULongLong();
    if (changed.contains("Transferred")) {
        qulonglong tr = changed.value("Transferred").toULongLong();
        if (m_transferSize > 0) {
            m_progress = qMin<qreal>(1.0, qreal(tr) / qreal(m_transferSize));
            emit progressChanged();
        }
    }
    if (changed.contains("Status")) {
        QString status = changed.value("Status").toString();
        qDebug() << "OBEX transfer status:" << status;
        if (status == "complete") {
            m_progress = 1.0;
            emit progressChanged();
            completeCurrentTransfer();
        } else if (status == "error") {
            failCurrentTransfer("rejected", QString());
        }
    }
}

void BtTransfer::removeObexSession()
{
    if (!m_sessionPath.path().isEmpty()) {
        QDBusMessage rmMsg = QDBusMessage::createMethodCall(
            "org.bluez.obex", "/org/bluez/obex", "org.bluez.obex.Client1", "RemoveSession");
        rmMsg << m_sessionPath;
        QDBusConnection::sessionBus().call(rmMsg, QDBus::Block, 3000);
        m_sessionPath = QDBusObjectPath();
    }
}

void BtTransfer::failCurrentTransfer(const QString &code, const QString &reason)
{
    qWarning() << "Transfer error:" << code << reason;
    removeObexSession();
    m_queue.clear();
    m_totalFiles = 0;
    m_currentFileIndex = 0;
    m_error = true;
    m_errorCode = code;
    m_errorMessage = reason;
    m_busy = false;
    m_transferPath.clear();
    m_currentFile.clear();
    emit queueChanged();
    emit errorChanged();
    emit progressChanged();
}

void BtTransfer::completeCurrentTransfer()
{
    removeObexSession();
    if (!m_queue.isEmpty()) m_queue.takeFirst();
    m_transferPath.clear();
    m_busy = false;

    if (m_queue.isEmpty()) {
        m_currentFile.clear();
        m_finished = true;
        emit finishedChanged();
    } else {
        processQueue();
    }
    emit progressChanged();
}
