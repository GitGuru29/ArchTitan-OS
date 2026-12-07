#include "shellcontroller.h"

#include <QQuickWindow>
#include <QGuiApplication>
#include <QScreen>
#include <QProcess>
#include <LayerShellQt/window.h>
#include <iostream>

ShellController::ShellController(QObject *parent)
    : QObject(parent)
{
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
    QProcess::startDetached(QStringLiteral("qs"), {QStringLiteral("-c"), QStringLiteral("ii"), QStringLiteral("ipc"), QStringLiteral("call"), QStringLiteral("search"), QStringLiteral("workspacesToggle")});
}

void ShellController::showWorkspaceHud()
{
    QProcess::startDetached(QStringLiteral("qs"), {QStringLiteral("-c"), QStringLiteral("ii"), QStringLiteral("ipc"), QStringLiteral("call"), QStringLiteral("search"), QStringLiteral("open")});
}

void ShellController::hideWorkspaceHud()
{
    QProcess::startDetached(QStringLiteral("qs"), {QStringLiteral("-c"), QStringLiteral("ii"), QStringLiteral("ipc"), QStringLiteral("call"), QStringLiteral("search"), QStringLiteral("close")});
}

void ShellController::registerSpotlightWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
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
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        auto *screen = window->screen() ? window->screen() : QGuiApplication::primaryScreen();
        int availHeight = screen ? screen->availableGeometry().height() : 1080;

        int topMargin = 8;
        int bottomMargin = 8;
        int rightMargin = 14;
        int panelWidth = 408;
        int targetHeight = qMax(480, availHeight - topMargin - bottomMargin);

        layer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop |
            LayerShellQt::Window::AnchorRight |
            LayerShellQt::Window::AnchorBottom
        ));
        layer->setMargins(QMargins(0, topMargin, rightMargin, bottomMargin));
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        layer->setScope(QStringLiteral("titan-quicksettings"));

        window->setWidth(panelWidth);
        window->setHeight(targetHeight);
    }
}

void ShellController::registerSysmonWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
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
}

void ShellController::registerMenuWindow(QObject *obj)
{
    auto *window = qobject_cast<QQuickWindow *>(obj);
    if (!window) return;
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
    // Host-style overview: full-screen layer with a dimmed scrim and centred
    // sheet. The QML root owns its size, so don't force a fixed window here.
    auto *layer = LayerShellQt::Window::get(window);
    if (layer) {
        layer->setLayer(LayerShellQt::Window::LayerOverlay);
        layer->setAnchors(LayerShellQt::Window::Anchors(
            LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorBottom |
            LayerShellQt::Window::AnchorLeft | LayerShellQt::Window::AnchorRight));
        layer->setMargins(QMargins(0, 0, 0, 0));
        layer->setExclusiveZone(0);
        layer->setKeyboardInteractivity(LayerShellQt::Window::KeyboardInteractivityOnDemand);
        layer->setScope(QStringLiteral("titan-workspace-hud"));
    }
}
