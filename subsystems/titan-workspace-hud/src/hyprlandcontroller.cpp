#include <QRectF>
#include <QtConcurrentRun>
#include "hyprlandcontroller.h"

#include <QLocalSocket>
#include <QProcess>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFileInfo>
#include <QDir>
#include <QIcon>
#include <QSet>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QDateTime>
#include <QDebug>

HyprlandController::HyprlandController(QObject *parent)
    : QObject(parent)
{
    m_refreshDebounce.setSingleShot(true);
    connect(&m_refreshDebounce, &QTimer::timeout, this, &HyprlandController::refresh);
    connect(&m_snapshot, &QFutureWatcherBase::finished, this, &HyprlandController::applySnapshot);
    m_captureTimeout.setSingleShot(true);
    connect(&m_captureTimeout, &QTimer::timeout, &m_capture, &QProcess::kill);
    connect(&m_capture, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
        m_captureTimeout.stop();
        if (!m_capturing.isEmpty() && status == QProcess::NormalExit && !code) {
            const auto path = m_thumbDir.filePath(m_capturing + ".jpg");
            if (QFile::rename(m_thumbDir.filePath("pending.jpg"), path)) {
                m_cached.append(m_capturing);
                while (m_cached.size() > 12)
                    QFile::remove(m_thumbDir.filePath(m_cached.takeFirst() + ".jpg"));
            }
        }
        m_capturing.clear();
        captureNext();
    });
    connectEventSocket();
    if (m_eventSocket) m_refreshDebounce.start(500);
}

void HyprlandController::connectEventSocket()
{
    QString instanceSig = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (instanceSig.isEmpty() || runtimeDir.isEmpty()) return;
    QString sockPath = runtimeDir + "/hypr/" + instanceSig + "/.socket2.sock";

    if (m_eventSocket) {
        m_eventSocket->deleteLater();
        m_eventSocket = nullptr;
    }
    m_eventSocket = new QLocalSocket(this);
    connect(m_eventSocket, &QLocalSocket::readyRead, this, [this]() {
        m_eventBuffer += m_eventSocket->readAll();
        while (true) {
            int nl = m_eventBuffer.indexOf('\n');
            if (nl < 0) break;
            QString line = QString::fromUtf8(m_eventBuffer.left(nl)).trimmed();
            m_eventBuffer.remove(0, nl + 1);
            if (!line.isEmpty()) handleHyprEvent(line);
        }
    });
    connect(m_eventSocket, &QLocalSocket::disconnected, this, [this]() {
        QTimer::singleShot(1000, this, [this]() { connectEventSocket(); });
    });
    m_eventSocket->connectToServer(sockPath);
}

void HyprlandController::handleHyprEvent(const QString &line)
{
    const QString ev = line.section(">>", 0, 0);
    if (ev == "workspace" || ev == "workspacev2" || ev == "openwindow"
        || ev == "closewindow" || ev == "movewindow" || ev == "movewindowv2"
        || ev == "focusedmon" || ev == "renameworkspace" || ev == "changefloatingmode"
        || (m_overviewOpen && ev == "activewindowv2")) {
        m_regions.clear();
        m_refreshDebounce.start(m_overviewOpen ? 65 : 450);
    }
}

QByteArray HyprlandController::queryHyprland(const QString &cmd)
{
    QString instanceSig = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (!instanceSig.isEmpty() && !runtimeDir.isEmpty()) {
        QString sockPath = runtimeDir + "/hypr/" + instanceSig + "/.socket.sock";
        QLocalSocket sock;
        sock.connectToServer(sockPath);
        if (sock.waitForConnected(150)) {
            sock.write(cmd.toUtf8());
            sock.flush();
            sock.waitForBytesWritten(150);
            QByteArray response;
            while (sock.waitForReadyRead(250)) {
                response += sock.readAll();
            }
            if (!response.isEmpty()) {
                return response;
            }
        }
    }

    // Fallback to hyprctl process
    QStringList args;
    if (cmd.startsWith("j/")) {
        args << "-j" << cmd.mid(2);
    } else {
        args = cmd.split(' ', Qt::SkipEmptyParts);
    }
    QProcess proc;
    proc.start("hyprctl", args);
    if (proc.waitForFinished(400)) {
        return proc.readAllStandardOutput();
    }
    return QByteArray();
}

void HyprlandController::dispatchHyprland(const QString &cmd)
{
    QString instanceSig = qEnvironmentVariable("HYPRLAND_INSTANCE_SIGNATURE");
    QString runtimeDir = qEnvironmentVariable("XDG_RUNTIME_DIR");
    if (!instanceSig.isEmpty() && !runtimeDir.isEmpty()) {
        QString sockPath = runtimeDir + "/hypr/" + instanceSig + "/.socket.sock";
        QLocalSocket sock;
        sock.connectToServer(sockPath);
        if (sock.waitForConnected(150)) {
            QString fullCmd = "dispatch " + cmd;
            sock.write(fullCmd.toUtf8());
            sock.flush();
            sock.waitForBytesWritten(150);
            return;
        }
    }

    QProcess::startDetached("hyprctl", QStringList{"dispatch"} << cmd.split(' ', Qt::SkipEmptyParts));
}

void HyprlandController::switchToWorkspace(int wsId)
{
    dispatchHyprland(QString("workspace %1").arg(wsId));
}

void HyprlandController::focusWindow(const QString &address)
{
    dispatchHyprland(QString("focuswindow address:%1").arg(address));
}

void HyprlandController::closeWindow(const QString &address)
{
    dispatchHyprland(QString("closewindow address:%1").arg(address));
    m_refreshDebounce.start(65);
}

void HyprlandController::moveWindowToWorkspace(const QString &address, int targetWs)
{
    dispatchHyprland(QString("movetoworkspacesilent %1,address:%2").arg(targetWs).arg(address));
    m_refreshDebounce.start(65);
}

QString HyprlandController::resolveIcon(const QString &appClass)
{
    return "image://icon/" + appClass;
}

void HyprlandController::setOverviewOpen(bool open)
{
    m_overviewOpen = open;
    m_refreshDebounce.stop();
    m_regions.clear();
    if (open) {
        m_capturing.clear();
        if (m_capture.state() != QProcess::NotRunning) m_capture.kill();
        refresh();
    } else if (m_eventSocket) {
        m_refreshDebounce.start(450);
    }
}

void HyprlandController::refresh()
{
    if (m_refreshing) {
        m_refreshPending = true;
        return;
    }
    m_refreshing = true;
    m_snapshot.setFuture(QtConcurrent::run(&HyprlandController::readState, m_overviewOpen));
}

HyprlandController::Snapshot HyprlandController::readState(bool overview)
{
    Snapshot state;
    const auto monitors = QJsonDocument::fromJson(queryHyprland("j/monitors")).array();
    const auto clients = QJsonDocument::fromJson(queryHyprland("j/clients")).array();
    const auto activeWinAddress = overview
        ? QJsonDocument::fromJson(queryHyprland("j/activewindow")).object()["address"].toString()
        : QString();

    if (overview) {
        const QDir config(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + "/archtitan");
        QString path = "/usr/share/backgrounds/archtitan/wallpaper.png";
        QFile wallpaper(config.filePath("wallpaper"));
        if (wallpaper.open(QFile::ReadOnly)) {
            const auto original = QString::fromUtf8(wallpaper.readLine()).trimmed();
            if (QFileInfo(original).isFile()) path = original;
        }
        QFile adaptive(config.filePath("adaptive-wallpaper.json"));
        if (adaptive.open(QFile::ReadOnly)) {
            auto settings = QJsonDocument::fromJson(adaptive.readAll()).object();
            const auto adapted = settings["lastAdaptedWallpaper"].toString();
            if (settings["enabled"].toBool(true) && QFileInfo(adapted).isFile()) path = adapted;
        }
        if (QFileInfo(path).isFile()) state.wallpaper = QUrl::fromLocalFile(path);
    }

    // Audio PIDs from PulseAudio/PipeWire sink-inputs
    QSet<int> audioPids;
    QProcess proc;
    if (overview) proc.start("pactl", QStringList{"list", "sink-inputs"});
    if (overview && proc.waitForFinished(100)) {
        QString out = QString::fromUtf8(proc.readAllStandardOutput());
        const QStringList blocks = out.split("Sink Input #", Qt::SkipEmptyParts);
        static QRegularExpression pidRe(R"RAW(application\.process\.id\s*=\s*"(\d+)")RAW");
        for (const QString &blk : blocks) {
            if (blk.contains("Corked: no")) {
                auto match = pidRe.match(blk);
                if (match.hasMatch()) {
                    audioPids.insert(match.captured(1).toInt());
                }
            }
        }
    } else if (overview) {
        proc.kill();
        proc.waitForFinished(30);
    }

    QMap<int, QRectF> screens;
    QMap<int, QString> names;
    QMap<int, QVariantList> groups;
    QSet<int> audible;
    for (const auto &value : monitors) {
        const auto monitor = value.toObject();
        auto ws = monitor["activeWorkspace"].toObject();
        const int id = ws["id"].toInt(1);
        if (monitor["focused"].toBool()) state.active = qMax(1, id);
        names[id] = ws["name"].toString();
        const double scale = qMax(0.1, monitor["scale"].toDouble(1));
        QSizeF size(monitor["width"].toDouble(1920), monitor["height"].toDouble(1080));
        if (monitor["transform"].toInt() & 1) size.transpose();
        screens.insert(monitor["id"].toInt(),
                       QRectF(QPointF(monitor["x"].toDouble(), monitor["y"].toDouble()), size / scale));
    }
    groups.insert(state.active, {});
    static const QRegularExpression addressPattern("^0x[0-9a-fA-F]+$");
    for (const auto &value : clients) {
        const auto client = value.toObject();
        const auto workspace = client["workspace"].toObject();
        const int id = workspace["id"].toInt();
        const QString address = client["address"].toString();
        if (id < 1 || !client["mapped"].toBool(true) || !addressPattern.match(address).hasMatch()) continue;
        names[id] = workspace["name"].toString();
        if (audioPids.contains(client["pid"].toInt(-1))) audible.insert(id);
        const QRectF screen = screens.value(client["monitor"].toInt(), QRectF(0, 0, 1920, 1080));
        const auto at = client["at"].toArray();
        const auto size = client["size"].toArray();
        const int x = at.at(0).toInt(), y = at.at(1).toInt();
        const int w = size.at(0).toInt(), h = size.at(1).toInt();
        const double nw = qBound(0.08, w / qMax(1.0, screen.width()), 1.0);
        const double nh = qBound(0.08, h / qMax(1.0, screen.height()), 1.0);
        const auto app = client["class"].toString();
        QString label = app.section('.', -1);
        if (!label.isEmpty()) label[0] = label[0].toUpper();
        groups[id].append(QVariantMap{
            {"address", address}, {"class", app}, {"label", label},
            {"title", client["title"].toString()}, {"icon", resolveIcon(app)},
            {"rxN", qBound(0.0, (x - screen.x()) / qMax(1.0, screen.width()), 1.0 - nw)},
            {"ryN", qBound(0.0, (y - screen.y()) / qMax(1.0, screen.height()), 1.0 - nh)},
            {"rwN", nw}, {"rhN", nh}, {"isFocused", address == activeWinAddress}
        });
        if (!overview && id == state.active && w > 50 && h > 50 && state.regions.size() < 6
            && !client["hidden"].toBool() && screen.contains(QRectF(x, y, w, h))) {
            state.regions[address] = QString("%1,%2 %3x%4").arg(x).arg(y).arg(w).arg(h);
        }
    }
    for (auto it = groups.cbegin(); it != groups.cend(); ++it) {
        const int id = it.key();
        QString name = names.value(id);
        if (name.isEmpty() || name == QString::number(id))
            name = it->isEmpty() ? QString() : it->first().toMap().value("label").toString();
        state.spaces.append(QVariantMap{
            {"id", id}, {"name", name.isEmpty() ? QString("Desktop") : name},
            {"windows", it.value()}, {"hasAudio", audible.contains(id)}
        });
    }
    return state;
}

void HyprlandController::applySnapshot()
{
    m_refreshing = false;
    if (m_refreshPending) {
        m_refreshPending = false;
        refresh();
        return;
    }

    auto state = m_snapshot.result();
    QSet<QString> current;
    for (auto &space : state.spaces) {
        auto map = space.toMap();
        auto windows = map["windows"].toList();
        for (auto &entry : windows) {
            auto win = entry.toMap();
            const QString address = win["address"].toString();
            current.insert(address);
            if (m_cached.contains(address)) {
                win["thumbnail"] = QUrl::fromLocalFile(m_thumbDir.filePath(address + ".jpg"));
                entry = win;
            }
        }
        map["windows"] = windows;
        space = map;
    }
    for (int i = m_cached.size() - 1; i >= 0; --i) {
        if (!current.contains(m_cached[i]))
            QFile::remove(m_thumbDir.filePath(m_cached.takeAt(i) + ".jpg"));
    }
    if (m_overviewOpen && !state.wallpaper.isEmpty()) m_wallpaper = state.wallpaper;
    m_activeWorkspace = state.active;
    m_workspaces = state.spaces;
    emit stateChanged();
    if (!m_overviewOpen && m_thumbDir.isValid() && !QStandardPaths::findExecutable("grim").isEmpty()) {
        m_regions = state.regions;
        captureNext();
    }
}

// Bounded fallback for compositors without per-window capture. Only one small
// image is in flight, and the overview itself is never sampled.
void HyprlandController::captureNext()
{
    if (m_overviewOpen || m_capture.state() != QProcess::NotRunning || m_regions.isEmpty()) return;
    m_capturing = m_regions.firstKey();
    const QString region = m_regions.take(m_capturing);
    if (m_cached.removeOne(m_capturing))
        QFile::remove(m_thumbDir.filePath(m_capturing + ".jpg"));
    m_capture.start("grim", {"-s", "0.35", "-g", region, "-t", "jpeg", m_thumbDir.filePath("pending.jpg")});
    m_captureTimeout.start(800);
}
