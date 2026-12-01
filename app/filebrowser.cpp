#include "filebrowser.h"

#include <QDir>
#include <QFileInfo>
#include <QStandardPaths>
#include <QVariantMap>

FileBrowser::FileBrowser(QObject *parent) : QObject(parent)
{
    QString dl = downloadsPath();
    if (!dl.isEmpty() && QDir(dl).exists()) {
        openPath(dl);
    } else {
        openPath(homePath());
    }
}

QString FileBrowser::currentPath() const { return m_currentPath; }
QVariantList FileBrowser::entries() const { return m_entries; }
bool FileBrowser::canGoUp() const { return !m_currentPath.isEmpty() && m_currentPath != "/"; }

QString FileBrowser::homePath() const
{
    QString p = QStandardPaths::writableLocation(QStandardPaths::HomeLocation);
    return p.isEmpty() ? QString("/home/phablet") : p;
}

QString FileBrowser::downloadsPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::DownloadLocation);
}

QString FileBrowser::picturesPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::PicturesLocation);
}

QString FileBrowser::documentsPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation);
}

QString FileBrowser::musicPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::MusicLocation);
}

QString FileBrowser::videosPath() const
{
    return QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
}

void FileBrowser::openPath(const QString &path)
{
    QDir dir(path);
    if (!dir.exists()) return;

    m_currentPath = dir.absolutePath();
    emit currentPathChanged();

    QVariantList list;
    QFileInfoList items = dir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Readable,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);

    for (const QFileInfo &fi : items) {
        QVariantMap entry;
        entry["name"] = fi.fileName();
        entry["path"] = fi.absoluteFilePath();
        entry["isDir"] = fi.isDir();
        entry["size"] = fi.isDir() ? 0 : fi.size();
        list.append(entry);
    }

    m_entries = list;
    emit entriesChanged();
}

void FileBrowser::goUp()
{
    if (!canGoUp()) return;
    QDir dir(m_currentPath);
    if (dir.cdUp()) {
        openPath(dir.absolutePath());
    }
}
