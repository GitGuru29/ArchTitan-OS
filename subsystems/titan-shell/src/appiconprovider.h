#pragma once

#include <QQuickImageProvider>
#include <QIcon>
#include <QPixmap>
#include <QFile>
#include <QFileInfo>
#include <QDir>

class AppIconProvider : public QQuickImageProvider
{
public:
    AppIconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        const int targetW = requestedSize.width() > 0 ? requestedSize.width() : 64;
        const int targetH = requestedSize.height() > 0 ? requestedSize.height() : 64;

        if (id.isEmpty()) {
            return QPixmap();
        }

        if (id.startsWith(QLatin1Char('/')) && QFile::exists(id)) {
            QPixmap pix(id);
            if (!pix.isNull()) {
                QPixmap scaled = pix.scaled(targetW, targetH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                if (size) *size = scaled.size();
                return scaled;
            }
        }

        const QString lower = id.toLower();
        QStringList candidates;
        auto addCand = [&candidates](const QString &c) {
            if (!c.isEmpty() && !candidates.contains(c)) candidates.append(c);
        };

        addCand(id);
        addCand(lower);

        QString noIde = lower; noIde.remove(QStringLiteral("-ide")); addCand(noIde);
        QString noKde = lower; noKde.remove(QStringLiteral("org.kde.")); addCand(noKde);
        QString noGoogle = lower; noGoogle.remove(QStringLiteral("google-")); addCand(noGoogle);
        addCand(lower.split(QLatin1Char('-')).first());
        addCand(lower.split(QLatin1Char('.')).last());

        if (lower.contains(QStringLiteral("chrome"))) candidates.prepend(QStringLiteral("google-chrome"));
        if (lower.contains(QStringLiteral("antigravity"))) candidates.prepend(QStringLiteral("antigravity-ide"));
        if (lower.contains(QStringLiteral("kitty"))) candidates.prepend(QStringLiteral("kitty"));
        if (lower.contains(QStringLiteral("firefox"))) candidates.prepend(QStringLiteral("firefox"));
        if (lower.contains(QStringLiteral("terminal"))) candidates.prepend(QStringLiteral("utilities-terminal"));
        if (lower.contains(QStringLiteral("settings"))) candidates.prepend(QStringLiteral("preferences-system"));
        if (lower.contains(QStringLiteral("calculator"))) candidates.prepend(QStringLiteral("accessories-calculator"));

        for (const QString &cand : candidates) {
            if (QIcon::hasThemeIcon(cand)) {
                QIcon icon = QIcon::fromTheme(cand);
                QPixmap pix = icon.pixmap(targetW, targetH);
                if (!pix.isNull()) {
                    if (size) *size = pix.size();
                    return pix;
                }
            }
        }

        const QString home = QDir::homePath();
        const QStringList baseDirs = {
            home + QStringLiteral("/.local/share/icons/hicolor/scalable/apps/"),
            home + QStringLiteral("/.local/share/icons/hicolor/128x128/apps/"),
            home + QStringLiteral("/.local/share/icons/hicolor/64x64/apps/"),
            QStringLiteral("/usr/share/icons/Papirus-Dark/48x48/apps/"),
            QStringLiteral("/usr/share/icons/Papirus/48x48/apps/"),
            QStringLiteral("/usr/share/icons/breeze-dark/apps/48/"),
            QStringLiteral("/usr/share/icons/breeze/apps/48/"),
            QStringLiteral("/usr/share/icons/hicolor/scalable/apps/"),
            QStringLiteral("/usr/share/icons/hicolor/256x256/apps/"),
            QStringLiteral("/usr/share/icons/hicolor/128x128/apps/"),
            QStringLiteral("/usr/share/icons/hicolor/64x64/apps/"),
            QStringLiteral("/usr/share/icons/hicolor/48x48/apps/"),
            QStringLiteral("/usr/share/pixmaps/")
        };

        for (const QString &cand : candidates) {
            for (const QString &dir : baseDirs) {
                for (const QString &ext : {QStringLiteral(".svg"), QStringLiteral(".png")}) {
                    const QString p = dir + cand + ext;
                    if (QFile::exists(p)) {
                        QPixmap pix(p);
                        if (!pix.isNull()) {
                            QPixmap scaled = pix.scaled(targetW, targetH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
                            if (size) *size = scaled.size();
                            return scaled;
                        }
                    }
                }
            }
        }

        // Return null pixmap so QML Image.status becomes Error and crisp fallback glyph renders cleanly
        return QPixmap();
    }
};
