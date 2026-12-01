#ifndef FILEBROWSER_H
#define FILEBROWSER_H

#include <QObject>
#include <QString>
#include <QVariantList>

class FileBrowser : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString currentPath READ currentPath NOTIFY currentPathChanged)
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged)
    Q_PROPERTY(bool canGoUp READ canGoUp NOTIFY currentPathChanged)

public:
    explicit FileBrowser(QObject *parent = nullptr);

    QString currentPath() const;
    QVariantList entries() const;
    bool canGoUp() const;

    Q_INVOKABLE void openPath(const QString &path);
    Q_INVOKABLE void goUp();
    Q_INVOKABLE QString homePath() const;
    Q_INVOKABLE QString downloadsPath() const;
    Q_INVOKABLE QString picturesPath() const;
    Q_INVOKABLE QString documentsPath() const;
    Q_INVOKABLE QString musicPath() const;
    Q_INVOKABLE QString videosPath() const;

signals:
    void currentPathChanged();
    void entriesChanged();

private:
    QString m_currentPath;
    QVariantList m_entries;
};

#endif // FILEBROWSER_H
