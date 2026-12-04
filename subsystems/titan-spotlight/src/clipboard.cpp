#include "clipboard.h"

#include <QGuiApplication>
#include <QClipboard>
#include <QProcess>
#include <QStringList>

QList<ClipboardEntry> ClipboardManager::getRecent(int limit)
{
    QList<ClipboardEntry> list;
    QProcess proc;
    proc.start(QStringLiteral("cliphist"), {QStringLiteral("list")});
    if (!proc.waitForFinished(400)) {
        proc.kill();
        return list;
    }

    const QString output = QString::fromUtf8(proc.readAllStandardOutput());
    const QStringList lines = output.split(QLatin1Char('\n'), Qt::SkipEmptyParts);

    for (const QString &line : lines) {
        if (line.trimmed().isEmpty()) continue;
        ClipboardEntry entry;
        entry.rawLine = line;

        // cliphist line format is: "<id>\t<content preview>"
        const int tabIdx = line.indexOf(QLatin1Char('\t'));
        if (tabIdx >= 0) {
            entry.preview = line.mid(tabIdx + 1).trimmed();
        } else {
            entry.preview = line.trimmed();
        }

        list.append(entry);
        if (list.size() >= limit) break;
    }

    return list;
}

QString ClipboardManager::decodePreview(const QString &rawLine, int maxChars)
{
    if (rawLine.isEmpty()) return {};

    QProcess decodeProc;
    decodeProc.start(QStringLiteral("cliphist"), {QStringLiteral("decode")});
    if (!decodeProc.waitForStarted(250)) {
        return {};
    }
    decodeProc.write(rawLine.toUtf8());
    decodeProc.closeWriteChannel();

    if (!decodeProc.waitForFinished(400)) {
        decodeProc.kill();
        return {};
    }

    const QByteArray data = decodeProc.readAllStandardOutput();
    if (data.isEmpty()) return {};

    // Binary / image guard: check for NUL bytes in sample
    const int sampleLen = qMin(data.size(), 512);
    for (int i = 0; i < sampleLen; ++i) {
        if (data.at(i) == '\0') {
            return QStringLiteral("[Binary clipboard item · %1 bytes]").arg(data.size());
        }
    }

    QString text = QString::fromUtf8(data);
    if (text.size() > maxChars) {
        text = text.left(maxChars) + QStringLiteral("\n…");
    }
    return text;
}

bool ClipboardManager::selectEntry(const QString &rawLine)
{
    if (rawLine.isEmpty()) return false;

    QProcess decodeProc;
    decodeProc.start(QStringLiteral("cliphist"), {QStringLiteral("decode")});
    if (!decodeProc.waitForStarted(300)) {
        return false;
    }
    decodeProc.write(rawLine.toUtf8());
    decodeProc.closeWriteChannel();
    if (!decodeProc.waitForFinished(500)) {
        decodeProc.kill();
        return false;
    }

    const QByteArray payload = decodeProc.readAllStandardOutput();
    if (payload.isEmpty()) return false;

    // Pipe raw bytes directly into wl-copy (no shell quoting / injection risk)
    QProcess copyProc;
    copyProc.setStandardOutputFile(QProcess::nullDevice());
    copyProc.setStandardErrorFile(QProcess::nullDevice());
    copyProc.start(QStringLiteral("wl-copy"), {});
    if (copyProc.waitForStarted(250)) {
        copyProc.write(payload);
        copyProc.closeWriteChannel();
        copyProc.waitForFinished(300);
        return true;
    }

    if (auto *cb = QGuiApplication::clipboard()) {
        cb->setText(QString::fromUtf8(payload));
        return true;
    }
    return false;
}

bool ClipboardManager::copyText(const QString &text)
{
    QProcess copyProc;
    copyProc.setStandardOutputFile(QProcess::nullDevice());
    copyProc.setStandardErrorFile(QProcess::nullDevice());
    copyProc.start(QStringLiteral("wl-copy"), {});
    if (copyProc.waitForStarted(250)) {
        copyProc.write(text.toUtf8());
        copyProc.closeWriteChannel();
        copyProc.waitForFinished(300);
        return true;
    }

    if (auto *cb = QGuiApplication::clipboard()) {
        cb->setText(text);
        return true;
    }
    return false;
}
