#ifndef BTTRANSFER_H
#define BTTRANSFER_H

#include <QObject>
#include <QString>
#include <QVariantList>
#include <QDBusObjectPath>
#include <QPair>
#include <QList>

class BtTransfer : public QObject
{
    Q_OBJECT
    Q_PROPERTY(qreal progress READ progress NOTIFY progressChanged)
    Q_PROPERTY(bool finished READ finished NOTIFY finishedChanged)
    Q_PROPERTY(bool error READ error NOTIFY errorChanged)
    Q_PROPERTY(QString errorCode READ errorCode NOTIFY errorChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY errorChanged)
    Q_PROPERTY(QString currentFile READ currentFile NOTIFY progressChanged)
    Q_PROPERTY(int totalFiles READ totalFiles NOTIFY queueChanged)
    Q_PROPERTY(int currentFileIndex READ currentFileIndex NOTIFY queueChanged)
    Q_PROPERTY(QVariantList pairedDevices READ pairedDevices NOTIFY pairedDevicesChanged)

public:
    explicit BtTransfer(QObject *parent = nullptr);

    qreal progress() const;
    bool finished() const;
    bool error() const;
    QString errorCode() const;
    QString errorMessage() const;
    QString currentFile() const;
    int totalFiles() const;
    int currentFileIndex() const;
    QVariantList pairedDevices() const;

    Q_INVOKABLE void refreshDevices();
    Q_INVOKABLE void sendFile(const QString &address, const QString &fileName);

signals:
    void progressChanged();
    void finishedChanged();
    void errorChanged();
    void queueChanged();
    void pairedDevicesChanged();

private slots:
    void onTransferPropsChanged(const QString &interface, const QVariantMap &changed, const QStringList &invalidated);

private:
    void processQueue();
    void startObexTransfer(const QString &address, const QString &filePath);
    void removeObexSession();
    void failCurrentTransfer(const QString &code, const QString &reason);
    void completeCurrentTransfer();

    qreal m_progress;
    bool m_finished;
    bool m_error;
    QString m_errorCode;
    QString m_errorMessage;
    QString m_currentFile;
    int m_totalFiles;
    int m_currentFileIndex;
    QVariantList m_pairedDevices;

    QList<QPair<QString, QString>> m_queue;
    QDBusObjectPath m_sessionPath;
    QString m_transferPath;
    qulonglong m_transferSize;
    bool m_busy;
};

#endif // BTTRANSFER_H
