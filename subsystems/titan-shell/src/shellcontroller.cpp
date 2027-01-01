#include "shellcontroller.h"

#include <QQuickWindow>
#include <QQmlEngine>
#include <QPixmapCache>
#include <QGuiApplication>
#include <QScreen>
#include <QProcess>
#include <QDateTime>
#include <LayerShellQt/window.h>
#include <iostream>

ShellController::ShellController(QObject *parent)
    : QObject(parent)
{
    m_trimTimer.setSingleShot(true);
    m_trimTimer.setInterval(350);
    connect(&m_trimTimer, &QTimer::timeout, this, [this]() {
        performTrim(true);
    });
}

bool ShellController::anySurfaceActive() const
{
    return m_spotlightActive || m_quicksettingsActive || m_sysmonActive ||
           m_menuActive || m_workspaceHudActive || m_mediaHudActive ||
           m_mediaIslandActive || m_popupActive;
}

void ShellController::setNotificationPopupActive(bool active)
{
    m_popupActive = active;
    if (!active) {
        trimMemory();
    }
}

void ShellController::trackWindow(QQuickWindow *window)
{
    if (!window) return;
    QPointer<QQuickWindow> ptr(window);
    if (!m_windows.contains(ptr)) {
        m_windows.append(ptr);
    }
}

void ShellController::releaseWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    window->releaseResources();
}

void ShellController::performTrim(bool allowClearCache)
{
    for (int i = m_windows.size() - 1; i >= 0; --i) {
        QQuickWindow *w = m_windows.at(i).data();
        if (!w) {
            m_windows.removeAt(i);
            continue;
        }
        if (!w->isVisible()) {
            w->releaseResources();
        }
    }
    QPixmapCache::clear();
    if (m_engine) {
        m_engine->collectGarbage();
        m_engine->trimComponentCache();
        if (allowClearCache && !anySurfaceActive()) {
            m_engine->clearComponentCache();
        }
    }
    malloc_trim(0);
}

void ShellController::trimMemory()
{
    performTrim(false);
    m_trimTimer.start();
}

void ShellController::setSpotlightActive(bool active)
{
    if (m_spotlightActive != active) {
        m_spotlightActive = active;
        emit spotlightActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::setQuicksettingsActive(bool active)
{
    if (m_quicksettingsActive != active) {
        m_quicksettingsActive = active;
        emit quicksettingsActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::setSysmonActive(bool active)
{
    if (m_sysmonActive != active) {
        m_sysmonActive = active;
        emit sysmonActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::setMenuActive(bool active)
{
    if (m_menuActive != active) {
        m_menuActive = active;
        emit menuActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::setWorkspaceHudActive(bool active)
{
    if (m_workspaceHudActive != active) {
        m_workspaceHudActive = active;
        emit workspaceHudActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::setMediaHudActive(bool active)
{
    if (m_mediaHudActive != active) {
        m_mediaHudActive = active;
        emit mediaHudActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::setMediaIslandActive(bool active)
{
    if (m_mediaIslandActive != active) {
        m_mediaIslandActive = active;
        emit mediaIslandActiveChanged();
        if (!active) trimMemory();
    }
}

void ShellController::toggleSpotlight()
{
    if (!m_spotlightActive) {
        setPendingClipboard(false);
        setSpotlightActive(true);
    } else {
        emit reqSpotlightToggle();
    }
}

void ShellController::showSpotlight()
{
    if (!m_spotlightActive) {
        setPendingClipboard(false);
        setSpotlightActive(true);
    } else {
        emit reqSpotlightShow();
    }
}

void ShellController::hideSpotlight()
{
    if (m_spotlightActive) {
        emit reqSpotlightHide();
    }
}

void ShellController::showSpotlightClipboard()
{
    setPendingClipboard(true);
    if (!m_spotlightActive) {
        setSpotlightActive(true);
    } else {
        emit reqSpotlightClipboard();
    }
}

void ShellController::toggleQuicksettings()
{
    if (!m_quicksettingsActive) {
        setPendingQsNotifs(false);
        setPendingQsWifi(false);
        setQuicksettingsActive(true);
    } else {
        emit reqQuicksettingsToggle();
    }
}

void ShellController::showQuicksettings()
{
    if (!m_quicksettingsActive) {
        setPendingQsNotifs(false);
        setPendingQsWifi(false);
        setQuicksettingsActive(true);
    } else {
        emit reqQuicksettingsShow();
    }
}

void ShellController::hideQuicksettings()
{
    if (m_quicksettingsActive) {
        emit reqQuicksettingsHide();
    }
}

void ShellController::showQuicksettingsWifi()
{
    setPendingQsWifi(true);
    if (!m_quicksettingsActive) {
        setQuicksettingsActive(true);
    } else {
        emit reqQuicksettingsWifi();
    }
}

void ShellController::showQuicksettingsNotifs()
{
    setPendingQsNotifs(true);
    if (!m_quicksettingsActive) {
        setQuicksettingsActive(true);
    } else {
        emit reqQuicksettingsNotifs();
    }
}

void ShellController::toggleSysmon()
{
    if (!m_sysmonActive) {
        setSysmonActive(true);
    } else {
        emit reqSysmonToggle();
    }
}

void ShellController::showSysmon()
{
    if (!m_sysmonActive) {
        setSysmonActive(true);
    } else {
        emit reqSysmonShow();
    }
}

void ShellController::hideSysmon()
{
    if (m_sysmonActive) {
        emit reqSysmonHide();
    }
}

void ShellController::toggleMenu()
{
    if (!m_menuActive) {
        setMenuActive(true);
    } else {
        emit reqMenuToggle();
    }
}

void ShellController::showMenu()
{
    if (!m_menuActive) {
        setMenuActive(true);
    } else {
        emit reqMenuShow();
    }
}

void ShellController::hideMenu()
{
    if (m_menuActive) {
        emit reqMenuHide();
    }
}

void ShellController::toggleWorkspaceHud()
{
    if (!m_workspaceHudActive) {
        setWorkspaceHudActive(true);
    } else {
        emit reqWorkspaceHudToggle();
    }
}

void ShellController::showWorkspaceHud()
{
    if (!m_workspaceHudActive) {
        setWorkspaceHudActive(true);
    } else {
        emit reqWorkspaceHudShow();
    }
}

void ShellController::hideWorkspaceHud()
{
    if (m_workspaceHudActive) {
        emit reqWorkspaceHudHide();
    }
}

void ShellController::toggleMediaHud()
{
    if (!m_mediaHudActive) {
        setMediaHudActive(true);
    } else {
        emit reqMediaHudToggle();
    }
}

void ShellController::showMediaHud()
{
    if (!m_mediaHudActive) {
        setMediaHudActive(true);
    } else {
        emit reqMediaHudShow();
    }
}

void ShellController::hideMediaHud()
{
    if (m_mediaHudActive) {
        emit reqMediaHudHide();
    }
}

void ShellController::showMediaIsland()
{
    if (!m_mediaIslandActive) {
        setMediaIslandActive(true);
    } else {
        emit reqMediaIslandShow();
    }
}

void ShellController::hideMediaIsland()
{
    if (m_mediaIslandActive) {
        emit reqMediaIslandHide();
    }
}

void ShellController::registerSpotlightWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        layer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight |
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setExclusiveZone(-1);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
        layer->setScope(QStringLiteral("titan-spotlight"));
    }
}

void ShellController::registerQuicksettingsWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        auto *screen = window->screen() ? window->screen() : QGuiApplication::primaryScreen();
        int availWidth  = screen ? screen->availableGeometry().width()  : 1920;
        int availHeight = screen ? screen->availableGeometry().height() : 1080;

        int topMargin    = 14;
        int targetWidth  = qMin(920, qMax(680, availWidth  - 32));
        int targetHeight = qMin(668, qMax(540, availHeight - 28));

        layer->setAnchors(LayerShellQt::Window::AnchorTop);
        layer->setMargins(QMargins(0, topMargin, 0, 0));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        layer->setScope(QStringLiteral("titan-quicksettings"));

        window->setWidth(targetWidth);
        window->setHeight(targetHeight);
    }
}

void ShellController::registerNotificationWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    if (auto *layer = LayerShellQt::Window::get(window)) {
        layer->setAnchors({LayerShellQt::Window::AnchorTop, LayerShellQt::Window::AnchorRight});
        layer->setMargins(QMargins(0, 14, 14, 0));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityNone);
        layer->setScope(QStringLiteral("titan-notification"));
    }
}

void ShellController::registerSysmonWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        auto *screen = window->screen() ? window->screen() : QGuiApplication::primaryScreen();
        int availHeight = screen ? screen->availableGeometry().height() : 1080;

        int topMargin = 8;
        int bottomMargin = 8;
        int leftMargin = 8;
        int panelWidth = 450;
        int targetHeight = qMax(480, availHeight - topMargin - bottomMargin);

        layer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorLeft |
            LayerShellQt::Window::AnchorTop |
            LayerShellQt::Window::AnchorBottom));
        layer->setMargins(QMargins(leftMargin, topMargin, 0, bottomMargin));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        layer->setScope(QStringLiteral("titan-sysmon"));
        window->setWidth(panelWidth);
        window->setHeight(targetHeight);
    }

    // Dismiss on click-away (layer surface only focuses after click; arm on activation
    // and close on the first deactivation after a short grace period for mapping flicker).
    QObject::connect(window, &QQuickWindow::activeChanged, window, [window]() {
        constexpr qint64 graceMs = 400;
        if (window->isActive()) {
            window->setProperty("titanFocusArmedAt", QDateTime::currentMSecsSinceEpoch());
            return;
        }
        const qint64 armedAt = window->property("titanFocusArmedAt").toLongLong();
        if (armedAt > 0 && QDateTime::currentMSecsSinceEpoch() - armedAt >= graceMs) {
            window->setProperty("titanFocusArmedAt", QVariant(0));
            QMetaObject::invokeMethod(window, "closePanel");
        }
    });
}

void ShellController::registerMenuWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        layer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight |
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setExclusiveZone(-1);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
        layer->setScope(QStringLiteral("titan-menu"));
    }
}

void ShellController::registerWorkspaceHudWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom |
            LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        layer->setMargins(QMargins(0, 0, 0, 0));
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityExclusive);
        layer->setScope(QStringLiteral("titan-workspace-hud"));
    }
}

void ShellController::registerMediaHudWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        // Full media controls panel (Super+M) — centered near top bar.
        layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setMargins(QMargins(0, 46, 0, 0));
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        layer->setScope(QStringLiteral("titan-media-controls"));
    }
}

void ShellController::registerMediaIslandWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
    trackWindow(window);
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        // Compact auto-popup island (track-change) — centered near top bar.
        layer->setAnchors(LayerShellQt::Window::Anchors(LayerShellQt::Window::AnchorTop));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setMargins(QMargins(0, 42, 0, 0));
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        layer->setScope(QStringLiteral("titan-media-island"));
    }
}
