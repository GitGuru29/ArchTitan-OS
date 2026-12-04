#pragma once

#include <QString>
#include <QList>

struct ClipboardEntry {
    QString rawLine;
    QString preview;
};

class ClipboardManager {
public:
    static QList<ClipboardEntry> getRecent(int limit = 30);
    static QString decodePreview(const QString &rawLine, int maxChars = 4000);
    static bool selectEntry(const QString &rawLine);
    static bool copyText(const QString &text);
};
