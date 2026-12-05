#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlPropertyMap>
#include <QQuickWindow>
#include <QQuickImageProvider>
#include <QSettings>
#include <QFileSystemWatcher>
#include <QFileInfo>
#include <QCommandLineParser>
#include <QCommandLineOption>
#include <QDateTime>
#include <QIcon>
#include <QPixmap>
#include <QFile>
#include <QDir>
#include <csignal>
#include <iostream>

#include <LayerShellQt/window.h>

#include "ipcserver.h"
#include "spotlightcontroller.h"

class AppIconProvider : public QQuickImageProvider
{
public:
    AppIconProvider() : QQuickImageProvider(QQuickImageProvider::Pixmap) {}

    QPixmap requestPixmap(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        int targetW = requestedSize.width() > 0 ? requestedSize.width() : 48;
        int targetH = requestedSize.height() > 0 ? requestedSize.height() : 48;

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

        return QPixmap();
    }
};

int main(int argc, char *argv[])
{
    qputenv("QML_DISABLE_DISK_CACHE", "1");
    if (qgetenv("QT_QPA_PLATFORM").isEmpty())
        qputenv("QT_QPA_PLATFORM", "wayland;xcb");
    qputenv("QT_WAYLAND_DISABLE_WINDOWDECORATION", "1");

    // CLI handling for immediate IPC client execution:
    if (argc > 1) {
        QString first = QString::fromUtf8(argv[1]).trimmed();
        if (first == QStringLiteral("-t") || first == QStringLiteral("--toggle") || first == QStringLiteral("toggle")) {
            if (IpcServer::sendCommand(QStringLiteral("TOGGLE"))) {
                return 0;
            }
        } else if (first == QStringLiteral("--show") || first == QStringLiteral("show")) {
            if (IpcServer::sendCommand(QStringLiteral("SHOW"))) {
                return 0;
            }
        } else if (first == QStringLiteral("--hide") || first == QStringLiteral("hide")) {
            if (IpcServer::sendCommand(QStringLiteral("HIDE"))) {
                return 0;
            }
            return 0;
        } else if (first == QStringLiteral("-c") || first == QStringLiteral("--clipboard") || first == QStringLiteral("clipboard")) {
            if (IpcServer::sendCommand(QStringLiteral("CLIPBOARD"))) {
                return 0;
            }
        }
    }

    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("titan-spotlight"));
    app.setApplicationDisplayName(QStringLiteral("ArchTitan Spotlight"));
    app.setOrganizationName(QStringLiteral("ArchTitan"));

    std::signal(SIGINT, [](int) { QGuiApplication::quit(); });
    std::signal(SIGTERM, [](int) { QGuiApplication::quit(); });

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("ArchTitan OS Native macOS-style Spotlight Launcher"));
    parser.addHelpOption();
    parser.addVersionOption();

    QCommandLineOption daemonOption({QStringLiteral("d"), QStringLiteral("daemon")}, QStringLiteral("Start hidden as background daemon"));
    QCommandLineOption toggleOption({QStringLiteral("t"), QStringLiteral("toggle")}, QStringLiteral("Toggle Spotlight"));
    QCommandLineOption showOption(QStringLiteral("show"), QStringLiteral("Show Spotlight"));
    QCommandLineOption hideOption(QStringLiteral("hide"), QStringLiteral("Hide Spotlight"));
    QCommandLineOption clipboardOption({QStringLiteral("c"), QStringLiteral("clipboard")}, QStringLiteral("Open in clipboard mode"));
    parser.addOption(daemonOption);
    parser.addOption(toggleOption);
    parser.addOption(showOption);
    parser.addOption(hideOption);
    parser.addOption(clipboardOption);
    parser.process(app);

    const bool startHidden = parser.isSet(daemonOption);
    const bool startClipboard = parser.isSet(clipboardOption);

    IpcServer ipc;
    if (!ipc.startServer()) {
        std::cerr << "[titan-spotlight] Note: Another instance may be active or listening.\n";
    }

    SpotlightController controller;
    if (startClipboard) {
        controller.setClipboardMode(true);
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("/usr/lib/qt6/qml"));
    engine.addImportPath(QStringLiteral("/usr/local/lib/qt6/qml"));
    const QString devQml = QDir::currentPath() + QStringLiteral("/titan-ui/build/qml");
    if (QDir(devQml).exists())
        engine.addImportPath(devQml);
    const QString airootQml = QDir::currentPath() + QStringLiteral("/airootfs/usr/lib/qt6/qml");
    if (QDir(airootQml).exists())
        engine.addImportPath(airootQml);
    engine.addImageProvider(QStringLiteral("icon"), new AppIconProvider());
    engine.rootContext()->setContextProperty(QStringLiteral("spotlight"), &controller);

    // Mirror ArchTitan Settings > Appearance > Glassmorphism live into QML (same as titan-shell)
    auto *appearance = QQmlPropertyMap::create(&app);
    auto refreshGlass = [appearance]() {
        QSettings settings(QStringLiteral("ArchTitan"), QStringLiteral("archtitan-settings"));
        appearance->insert(QStringLiteral("glassmorphism"),
                           settings.value(QStringLiteral("appearance/glassmorphism"), true).toBool());
    };
    refreshGlass();
    engine.rootContext()->setContextProperty(QStringLiteral("AppearanceSettings"), appearance);

    const QString settingsFile = QSettings(QStringLiteral("ArchTitan"),
                                           QStringLiteral("archtitan-settings")).fileName();
    auto *settingsWatcher = new QFileSystemWatcher(&app);
    settingsWatcher->addPath(QFileInfo(settingsFile).absolutePath());
    QObject::connect(settingsWatcher, &QFileSystemWatcher::directoryChanged,
                     &app, refreshGlass);

    const QUrl url(QStringLiteral("qrc:/qml/SpotlightWindow.qml"));
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url, &ipc, &controller, startHidden, startClipboard](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl) {
            QCoreApplication::exit(-1);
            return;
        }

        auto window = qobject_cast<QQuickWindow*>(obj);
        if (!window) return;

        LayerShellQt::Window *layer = LayerShellQt::Window::get(window);
        if (layer) {
            layer->setAnchors(LayerShellQt::Window::Anchors(
                LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight |
                LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom));
            layer->setLayer(LayerShellQt::Window::LayerOverlay);
            layer->setExclusiveZone(-1);
            layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
            layer->setScope(QStringLiteral("titan-spotlight"));
        }

        auto openWindow = [window, &controller, layer](bool clipboardMode = false) {
            controller.reset();
            if (clipboardMode) {
                controller.setClipboardMode(true);
            }
            if (layer) {
                layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
            }
            QMetaObject::invokeMethod(window, "openSpotlight");
        };

        auto closeWindow = [window, layer]() {
            if (layer) {
                layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
            }
            QMetaObject::invokeMethod(window, "closeSpotlight");
        };

        QObject::connect(&ipc, &IpcServer::toggleRequested, window, [window, openWindow, closeWindow]() {
            bool isOpen = window->property("spotlightOpen").toBool();
            if (isOpen) {
                closeWindow();
            } else {
                openWindow(false);
            }
        });

        QObject::connect(&ipc, &IpcServer::showRequested, window, [openWindow]() {
            openWindow(false);
        });

        QObject::connect(&ipc, &IpcServer::hideRequested, window, [closeWindow]() {
            closeWindow();
        });

        QObject::connect(&ipc, &IpcServer::clipboardRequested, window, [openWindow]() {
            openWindow(true);
        });

        QObject::connect(&controller, &SpotlightController::closeRequested, window, [closeWindow]() {
            closeWindow();
        });

        // Click-away / focus loss dismissal
        QObject::connect(window, &QQuickWindow::activeChanged, window, [window, closeWindow]() {
            constexpr qint64 graceMs = 400;
            if (window->isActive()) {
                window->setProperty("titanFocusArmedAt", QDateTime::currentMSecsSinceEpoch());
                return;
            }
            const qint64 armedAt = window->property("titanFocusArmedAt").toLongLong();
            if (armedAt > 0 && QDateTime::currentMSecsSinceEpoch() - armedAt >= graceMs) {
                window->setProperty("titanFocusArmedAt", QVariant(0));
                closeWindow();
            }
        });

        if (!startHidden) {
            openWindow(startClipboard);
        }
    }, Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
