#pragma once

#include <QString>
#include <QList>
#include <QDateTime>

struct FileEntry {
    QString name;
    QString path;
    QString displayPath; // Shortened with ~/
    QString parentDir;
    QString extension;
    qint64 sizeBytes = 0;
    qint64 modifiedEpoch = 0;
    bool isDir = false;
};

struct FileSearchResult {
    FileEntry entry;
    int score = 0;
};

class FileIndexer {
public:
    FileIndexer() = default;

    void ensureIndexed(bool force = false);
    QList<FileSearchResult> search(const QString &query, int limit = 8) const;

    static QString formatSize(qint64 bytes);
    static QString formatRelativeTime(qint64 epochSecs);
    static QString readTextPreview(const QString &path, int maxLines = 18, int maxChars = 1800);
    static int folderItemCount(const QString &dirPath, int cap = 999);

private:
    void scanDirectory(const QString &rootPath, int maxDepth, int &budget);
    static bool shouldSkipDir(const QString &name);
    static QString shortenHome(const QString &path, const QString &home);

    QList<FileEntry> m_entries;
    qint64 m_lastIndexedEpoch = 0;
    QString m_homePath;
};

