#include "fileindexer.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSet>
#include <QQueue>
#include <QPair>
#include <QTextStream>
#include <algorithm>

bool FileIndexer::shouldSkipDir(const QString &name)
{
    if (name.isEmpty() || name.startsWith(QLatin1Char('.'))) return true;
    static const QSet<QString> skip = {
        QStringLiteral("node_modules"),
        QStringLiteral("build"),
        QStringLiteral("cmake-build-debug"),
        QStringLiteral("cmake-build-release"),
        QStringLiteral("tmp-work"),
        QStringLiteral("target"),
        QStringLiteral("__pycache__"),
        QStringLiteral("venv"),
        QStringLiteral("dist"),
        QStringLiteral("out"),
        QStringLiteral("vendor"),
        QStringLiteral("Pods"),
        QStringLiteral("DerivedData")
    };
    return skip.contains(name);
}

QString FileIndexer::shortenHome(const QString &path, const QString &home)
{
    if (!home.isEmpty() && path.startsWith(home)) {
        return QStringLiteral("~") + path.mid(home.size());
    }
    return path;
}

void FileIndexer::ensureIndexed(bool force)
{
    const qint64 now = QDateTime::currentSecsSinceEpoch();
    if (!force && !m_entries.isEmpty() && (now - m_lastIndexedEpoch) < 60) {
        return;
    }

    m_homePath = QDir::homePath();
    m_entries.clear();
    m_lastIndexedEpoch = now;

    int budget = 5000;

    // 1. Direct children of $HOME (depth 1) so top-level folders/repos like ~/custom-os-build appear immediately
    QSet<QString> seenPaths;
    QDir homeDir(m_homePath);
    const QFileInfoList topEntries = homeDir.entryInfoList(
        QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Time);

    QStringList priorityRoots;
    static const QStringList knownPriority = {
        QStringLiteral("Projects"),
        QStringLiteral("Code"),
        QStringLiteral("Desktop"),
        QStringLiteral("Documents"),
        QStringLiteral("Downloads"),
        QStringLiteral("Pictures"),
        QStringLiteral("Videos"),
        QStringLiteral("Music"),
        QStringLiteral("Notes")
    };

    for (const QFileInfo &fi : topEntries) {
        if (budget <= 0) break;
        const QString name = fi.fileName();
        if (name.startsWith(QLatin1Char('.'))) continue;
        if (fi.isSymLink()) continue;

        FileEntry e;
        e.name = name;
        e.path = fi.absoluteFilePath();
        e.displayPath = shortenHome(e.path, m_homePath);
        e.parentDir = QStringLiteral("~");
        e.isDir = fi.isDir();
        e.extension = e.isDir ? QString() : fi.suffix().toLower();
        e.sizeBytes = e.isDir ? 0 : fi.size();
        e.modifiedEpoch = fi.lastModified().toSecsSinceEpoch();

        if (!seenPaths.contains(e.path)) {
            seenPaths.insert(e.path);
            m_entries.append(e);
            --budget;
        }

        if (fi.isDir() && !shouldSkipDir(name)) {
            if (knownPriority.contains(name)) {
                priorityRoots.prepend(e.path);
            } else {
                priorityRoots.append(e.path);
            }
        }
    }

    // 2. Bounded BFS walk inside user directories (priority dirs deeper, other top-level dirs shallow)
    for (const QString &root : priorityRoots) {
        if (budget <= 0) break;
        const QString baseName = QFileInfo(root).fileName();
        const int depth = knownPriority.contains(baseName) ? 3 : 2;
        scanDirectory(root, depth, budget);
    }
}

void FileIndexer::scanDirectory(const QString &rootPath, int maxDepth, int &budget)
{
    QQueue<QPair<QString, int>> queue;
    queue.enqueue({rootPath, 1});

    while (!queue.isEmpty() && budget > 0) {
        const auto [dirPath, depth] = queue.dequeue();
        QDir dir(dirPath);
        const QFileInfoList items = dir.entryInfoList(
            QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
            QDir::Time);

        int perDirCap = 180;
        for (const QFileInfo &fi : items) {
            if (budget <= 0 || perDirCap <= 0) break;
            const QString name = fi.fileName();
            if (name.startsWith(QLatin1Char('.')) || fi.isSymLink()) continue;

            const bool isDir = fi.isDir();
            if (isDir && shouldSkipDir(name)) continue;

            FileEntry e;
            e.name = name;
            e.path = fi.absoluteFilePath();
            e.displayPath = shortenHome(e.path, m_homePath);
            e.parentDir = shortenHome(fi.absolutePath(), m_homePath);
            e.isDir = isDir;
            e.extension = isDir ? QString() : fi.suffix().toLower();
            e.sizeBytes = isDir ? 0 : fi.size();
            e.modifiedEpoch = fi.lastModified().toSecsSinceEpoch();

            m_entries.append(e);
            --budget;
            --perDirCap;

            if (isDir && depth < maxDepth) {
                queue.enqueue({e.path, depth + 1});
            }
        }
    }
}

QList<FileSearchResult> FileIndexer::search(const QString &query, int limit) const
{
    QList<FileSearchResult> results;
    QString q = query.trimmed().toLower();
    if (q.isEmpty()) return results;

    // Direct path navigation if user types "~/..." or "/..."
    if (q.startsWith(QStringLiteral("~/")) || q.startsWith(QLatin1Char('/'))) {
        QString expanded = query.trimmed();
        if (expanded.startsWith(QStringLiteral("~/"))) {
            expanded = QDir::homePath() + expanded.mid(1);
        }

        QFileInfo directFi(expanded);
        QString dirToList;
        QString prefix;

        if (directFi.exists() && directFi.isDir() && expanded.endsWith(QLatin1Char('/'))) {
            dirToList = directFi.absoluteFilePath();
        } else {
            dirToList = directFi.absolutePath();
            prefix = directFi.fileName().toLower();
        }

        QDir dir(dirToList);
        if (dir.exists()) {
            const QFileInfoList items = dir.entryInfoList(
                QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot,
                QDir::DirsFirst | QDir::Name);
            const QString home = QDir::homePath();
            for (const QFileInfo &fi : items) {
                const QString nameLower = fi.fileName().toLower();
                if (!prefix.isEmpty() && !nameLower.contains(prefix)) continue;

                FileEntry e;
                e.name = fi.fileName();
                e.path = fi.absoluteFilePath();
                e.displayPath = shortenHome(e.path, home);
                e.parentDir = shortenHome(fi.absolutePath(), home);
                e.isDir = fi.isDir();
                e.extension = e.isDir ? QString() : fi.suffix().toLower();
                e.sizeBytes = e.isDir ? 0 : fi.size();
                e.modifiedEpoch = fi.lastModified().toSecsSinceEpoch();

                FileSearchResult sr;
                sr.entry = e;
                sr.score = nameLower.startsWith(prefix) ? 1000 : 600;
                results.append(sr);
                if (results.size() >= limit) break;
            }
        }
        return results;
    }

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    for (const FileEntry &e : m_entries) {
        const QString nameLower = e.name.toLower();
        int score = 0;

        if (nameLower == q) {
            score = 1400;
        } else if (nameLower.startsWith(q)) {
            score = 950 - qMin(200, (nameLower.length() - q.length()) * 3);
        } else if (nameLower.contains(QLatin1Char(' ') + q) ||
                   nameLower.contains(QLatin1Char('-') + q) ||
                   nameLower.contains(QLatin1Char('_') + q) ||
                   nameLower.contains(QLatin1Char('.') + q)) {
            score = 720;
        } else if (nameLower.contains(q)) {
            score = 520;
        } else if (q.size() >= 3 && e.displayPath.toLower().contains(q)) {
            score = 260;
        }

        if (score > 0) {
            // Mild recency boost (files modified within last 7 days)
            const qint64 ageDays = qMax<qint64>(0, (now - e.modifiedEpoch) / 86400);
            if (ageDays < 7) {
                score += static_cast<int>((7 - ageDays) * 12);
            }
            if (e.isDir) {
                score += 25;
            }
            results.append({e, score});
        }
    }

    std::sort(results.begin(), results.end(), [](const FileSearchResult &a, const FileSearchResult &b) {
        if (a.score != b.score) return a.score > b.score;
        return a.entry.modifiedEpoch > b.entry.modifiedEpoch;
    });

    if (results.size() > limit) {
        results = results.mid(0, limit);
    }
    return results;
}

QString FileIndexer::formatSize(qint64 bytes)
{
    if (bytes < 1024) return QStringLiteral("%1 B").arg(bytes);
    if (bytes < 1024 * 1024) return QStringLiteral("%1 KB").arg(QString::number(bytes / 1024.0, 'f', 1));
    if (bytes < 1024LL * 1024 * 1024) return QStringLiteral("%1 MB").arg(QString::number(bytes / (1024.0 * 1024.0), 'f', 1));
    return QStringLiteral("%1 GB").arg(QString::number(bytes / (1024.0 * 1024.0 * 1024.0), 'f', 2));
}

QString FileIndexer::formatRelativeTime(qint64 epochSecs)
{
    if (epochSecs <= 0) return QStringLiteral("Unknown");
    const qint64 diff = QDateTime::currentSecsSinceEpoch() - epochSecs;
    if (diff < 60) return QStringLiteral("Just now");
    if (diff < 3600) return QStringLiteral("%1m ago").arg(diff / 60);
    if (diff < 86400) return QStringLiteral("%1h ago").arg(diff / 3600);
    if (diff < 86400 * 7) return QStringLiteral("%1d ago").arg(diff / 86400);
    return QDateTime::fromSecsSinceEpoch(epochSecs).toString(QStringLiteral("MMM d, yyyy"));
}

QString FileIndexer::readTextPreview(const QString &path, int maxLines, int maxChars)
{
    QFileInfo fi(path);
    if (!fi.exists() || !fi.isFile() || !fi.isReadable()) return {};
    if (fi.size() == 0) return QStringLiteral("(Empty file)");
    if (fi.size() > 512 * 1024) return {}; // Skip large files

    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QByteArray sample = f.read(qMin<qint64>(fi.size(), 4096));
    if (sample.isEmpty()) return {};

    // Reject binary files cleanly
    for (char c : sample) {
        if (c == '\0') return {};
    }

    QString text = QString::fromUtf8(sample);
    QStringList lines = text.split(QLatin1Char('\n'));
    bool truncated = false;
    if (lines.size() > maxLines) {
        lines = lines.mid(0, maxLines);
        truncated = true;
    }
    QString joined = lines.join(QLatin1Char('\n'));
    if (joined.size() > maxChars) {
        joined = joined.left(maxChars);
        truncated = true;
    }
    if (truncated || fi.size() > sample.size()) {
        joined += QStringLiteral("\n…");
    }
    return joined;
}

int FileIndexer::folderItemCount(const QString &dirPath, int cap)
{
    QDir dir(dirPath);
    if (!dir.exists()) return 0;
    const QStringList list = dir.entryList(QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot);
    return qMin(list.size(), cap);
}

