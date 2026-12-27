#pragma once

#include <QObject>
#include <QFutureWatcher>
#include <QTemporaryDir>
#include <QUrl>
#include <QProcess>
#include <QVariantList>
#include <QVariantMap>
#include <QLocalSocket>
#include <QTimer>

class HyprlandController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QUrl wallpaper READ wallpaper NOTIFY stateChanged)
    Q_PROPERTY(int activeWorkspace READ activeWorkspace NOTIFY stateChanged)
    Q_PROPERTY(QVariantList workspaces READ workspaces NOTIFY stateChanged)

public:
    explicit HyprlandController(QObject *parent = nullptr);

    int activeWorkspace() const { return m_activeWorkspace; }
    QVariantList workspaces() const { return m_workspaces; }

    Q_INVOKABLE void refresh();
    QUrl wallpaper() const { return m_wallpaper; }
    Q_INVOKABLE void setOverviewOpen(bool open);
    Q_INVOKABLE void switchToWorkspace(int wsId);
    Q_INVOKABLE void focusWindow(const QString &address);
    Q_INVOKABLE void closeWindow(const QString &address);
    Q_INVOKABLE void moveWindowToWorkspace(const QString &address, int targetWs);

    static QString resolveIcon(const QString &appClass);

signals:
    void stateChanged();

private:
    struct Snapshot {
        int active = 1;
        QVariantList spaces;
        QUrl wallpaper;
        QMap<QString, QString> regions;
    };
    static Snapshot readState(bool overview);
    static QByteArray queryHyprland(const QString &cmd);
    void dispatchHyprland(const QString &cmd);
    void applySnapshot();
    void captureNext();
    QUrl m_wallpaper;
    QFutureWatcher<Snapshot> m_snapshot;
    bool m_refreshing = false;
    bool m_refreshPending = false;
    QTemporaryDir m_thumbDir;
    QProcess m_capture;
    QTimer m_captureTimeout;
    QMap<QString, QString> m_regions;
    QStringList m_cached;
    QString m_capturing;
    void connectEventSocket();
    void handleHyprEvent(const QString &line);

    bool m_overviewOpen = false;
    int m_activeWorkspace = 1;
    QVariantList m_workspaces;
    QLocalSocket *m_eventSocket = nullptr;
    QTimer m_refreshDebounce;
    QByteArray m_eventBuffer;
};
