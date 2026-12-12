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
    m_refreshDebounce.setInterval(180);
    connect(&m_refreshDebounce, &QTimer::timeout, this, [this]() {
        if (!m_overviewOpen) refresh();
    });
    connectEventSocket();
    refresh();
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
    // Refresh/capture on events that change what the overview should show.
    const QString ev = line.section(">>", 0, 0);
    if (ev == "workspace" || ev == "workspacev2"
        || ev == "openwindow" || ev == "closewindow"
        || ev == "movewindow" || ev == "movewindowv2"
        || ev == "activewindow" || ev == "activewindowv2"
        || ev == "focusedmon" ) {
        // When leaving a workspace, capture current visible state before model changes settle.
        if (!m_overviewOpen) {
            m_refreshDebounce.start();
        }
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
    refresh();
}

void HyprlandController::moveWindowToWorkspace(const QString &address, int targetWs)
{
    dispatchHyprland(QString("movetoworkspacesilent %1,address:%2").arg(targetWs).arg(address));
    refresh();
}

QString HyprlandController::resolveIcon(const QString &appClass)
{
    return "image://icon/" + appClass;
}

void HyprlandController::setOverviewOpen(bool open)
{
    m_overviewOpen = open;
    if (!open) {
        refresh();
    }
}

void HyprlandController::captureNow()
{
    // Synchronous capture of the currently visible workspace BEFORE overlay shows.
    QByteArray monData = queryHyprland("j/monitors");
    QByteArray clientData = queryHyprland("j/clients");
    int activeWs = 1;
    if (!monData.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(monData);
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array()) {
                QJsonObject m = v.toObject();
                if (m.value("focused").toBool()) {
                    activeWs = m.value("activeWorkspace").toObject().value("id").toInt(1);
                    break;
                }
            }
        }
    }
    QList<QJsonObject> activeClients;
    if (!clientData.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(clientData);
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array()) {
                QJsonObject c = v.toObject();
                int ws = c.value("workspace").toObject().value("id").toInt(-1);
                if (ws == activeWs) activeClients.append(c);
            }
        }
    }

    QString grimBin = QStandardPaths::findExecutable("grim");
    if (grimBin.isEmpty()) {
        refresh();
        return;
    }
    QString thumbDir = "/tmp/titan-thumbs";
    QDir().mkpath(thumbDir);
    for (const QJsonObject &c : activeClients) {
        QString address = c.value("address").toString();
        if (address.isEmpty()) continue;
        QString cleanAddress = address;
        cleanAddress.remove("0x");
        QString thumbPath = QString("%1/%2.png").arg(thumbDir, cleanAddress);
        QJsonArray atArr = c.value("at").toArray();
        QJsonArray szArr = c.value("size").toArray();
        int wx = atArr.size() >= 2 ? atArr.at(0).toInt(0) : 0;
        int wy = atArr.size() >= 2 ? atArr.at(1).toInt(0) : 0;
        int ww = szArr.size() >= 2 ? szArr.at(0).toInt(0) : 0;
        int wh = szArr.size() >= 2 ? szArr.at(1).toInt(0) : 0;
        if (ww > 50 && wh > 50) {
            QString geom = QString("%1,%2 %3x%4").arg(wx).arg(wy).arg(ww).arg(wh);
            QProcess::execute(grimBin, QStringList{"-g", geom, thumbPath});
        }
    }
    refresh();
}

void HyprlandController::refresh()
{
    QByteArray monData = queryHyprland("j/monitors");
    QByteArray clientData = queryHyprland("j/clients");
    QByteArray activeWinData = queryHyprland("j/activewindow");

    QString activeWinAddress;
    if (!activeWinData.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(activeWinData);
        if (doc.isObject()) {
            activeWinAddress = doc.object().value("address").toString();
        }
    }

    // Audio PIDs from PulseAudio/PipeWire sink-inputs
    QSet<int> audioPids;
    QProcess proc;
    proc.start("pactl", QStringList{"list", "sink-inputs"});
    if (proc.waitForFinished(100)) {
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
    } else {
        proc.kill();
        proc.waitForFinished(30);
    }

    int activeWs = 1;
    double monW = 1920.0;
    double monH = 1080.0;

    if (!monData.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(monData);
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array()) {
                QJsonObject m = v.toObject();
                if (m.value("focused").toBool()) {
                    activeWs = m.value("activeWorkspace").toObject().value("id").toInt(1);
                    monW = m.value("width").toDouble(1920.0);
                    monH = m.value("height").toDouble(1080.0);
                    break;
                }
            }
        }
    }
    m_activeWorkspace = activeWs;

    // Group clients by workspace (1..10)
    QMap<int, QList<QJsonObject>> clientMap;
    if (!clientData.isEmpty()) {
        QJsonDocument doc = QJsonDocument::fromJson(clientData);
        if (doc.isArray()) {
            for (const QJsonValue &v : doc.array()) {
                QJsonObject c = v.toObject();
                int ws = c.value("workspace").toObject().value("id").toInt(-1);
                if (ws >= 1 && ws <= 10) {
                    clientMap[ws].append(c);
                }
            }
        }
    }

    // Window rectangles are stored normalised (0..1) inside a workspace cell.
    // QML scales them to the real cell size so the overview adapts to any
    // monitor resolution instead of being locked to a fixed 236x136 card.
    QVariantList wsList;
    for (int wsId = 1; wsId <= 10; ++wsId) {
        QVariantMap wsObj;
        wsObj["id"] = wsId;
        wsObj["active"] = (wsId == activeWs);

        QVariantList winList;
        const auto &clients = clientMap.value(wsId);
        int numWins = clients.size();

        for (int i = 0; i < numWins; ++i) {
            const QJsonObject &c = clients.at(i);
            QJsonArray atArr = c.value("at").toArray();
            QJsonArray szArr = c.value("size").toArray();

            double wx = atArr.size() >= 2 ? atArr.at(0).toDouble(0.0) : 0.0;
            double wy = atArr.size() >= 2 ? atArr.at(1).toDouble(0.0) : 0.0;
            double ww = szArr.size() >= 2 ? szArr.at(0).toDouble(100.0) : 100.0;
            double wh = szArr.size() >= 2 ? szArr.at(1).toDouble(100.0) : 100.0;

            double nx, ny, nw, nh;
            if (numWins <= 4) {
                nx = monW > 0 ? wx / monW : 0.02;
                ny = monH > 0 ? wy / monH : 0.02;
                nw = monW > 0 ? ww / monW : 0.25;
                nh = monH > 0 ? wh / monH : 0.25;
            } else {
                const int subCol = i % 2;
                const int subRow = (i / 2) % 2;
                nw = 0.5;
                nh = 0.5;
                nx = subCol * 0.5;
                ny = subRow * 0.5;
                if (i >= 4) break;
            }

            nw = qBound(0.08, nw, 0.96);
            nh = qBound(0.08, nh, 0.96);
            nx = qBound(0.0, nx, 1.0 - nw);
            ny = qBound(0.0, ny, 1.0 - nh);

            QString appClass = c.value("class").toString();
            QString address = c.value("address").toString();
            QString title = c.value("title").toString();

            QVariantMap winObj;
            winObj["address"] = address;
            winObj["class"] = appClass;
            winObj["title"] = title;
            winObj["icon"] = resolveIcon(appClass);
            winObj["rxN"] = nx;
            winObj["ryN"] = ny;
            winObj["rwN"] = nw;
            winObj["rhN"] = nh;
            winObj["isFocused"] = (!activeWinAddress.isEmpty() && address == activeWinAddress);

            QString cleanAddress = address;
            cleanAddress.remove("0x");
            QString thumbDir = "/tmp/titan-thumbs";
            QString thumbPath = QString("%1/%2.png").arg(thumbDir, cleanAddress);
            if (QFile::exists(thumbPath)) {
                QFileInfo fi(thumbPath);
                winObj["thumbnail"] = "file://" + thumbPath + "?v=" + QString::number(fi.lastModified().toMSecsSinceEpoch());
            } else {
                winObj["thumbnail"] = "";
            }

            winList.append(winObj);
        }

        bool wsHasAudio = false;
        for (const QJsonObject &c : clients) {
            int pid = c.value("pid").toInt(-1);
            if (pid > 0 && audioPids.contains(pid)) {
                wsHasAudio = true;
                break;
            }
        }

        wsObj["windows"] = winList;
        wsObj["windowCount"] = numWins;
        wsObj["hasAudio"] = wsHasAudio;
        wsList.append(wsObj);
    }

    m_workspaces = wsList;
    emit stateChanged();

    if (activeWs >= 1 && activeWs <= 10) {
        captureActiveThumbnails(clientMap.value(activeWs));
    }
}

void HyprlandController::captureActiveThumbnails(const QList<QJsonObject> &activeClients, bool force)
{
    if (m_overviewOpen && !force) return;
    static qint64 lastCaptureMs = 0;
    qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
    // Throttle to avoid hammering grim, but keep it responsive.
    if (!force && (nowMs - lastCaptureMs < 400)) {
        return;
    }
    lastCaptureMs = nowMs;

    QString grimBin = QStandardPaths::findExecutable("grim");
    if (grimBin.isEmpty()) return;

    QString thumbDir = "/tmp/titan-thumbs";
    QDir().mkpath(thumbDir);

    for (const QJsonObject &c : activeClients) {
        QString address = c.value("address").toString();
        if (address.isEmpty()) continue;

        QString cleanAddress = address;
        cleanAddress.remove("0x");
        QString thumbPath = QString("%1/%2.png").arg(thumbDir, cleanAddress);

        QJsonArray atArr = c.value("at").toArray();
        QJsonArray szArr = c.value("size").toArray();
        int wx = atArr.size() >= 2 ? atArr.at(0).toInt(0) : 0;
        int wy = atArr.size() >= 2 ? atArr.at(1).toInt(0) : 0;
        int ww = szArr.size() >= 2 ? szArr.at(0).toInt(0) : 0;
        int wh = szArr.size() >= 2 ? szArr.at(1).toInt(0) : 0;

        if (ww > 50 && wh > 50) {
            QString geom = QString("%1,%2 %3x%4").arg(wx).arg(wy).arg(ww).arg(wh);
            QProcess *p = new QProcess(this);
            connect(p, &QProcess::finished, this, [this, p]() {
                p->deleteLater();
                updateThumbnails();
            });
            p->start(grimBin, QStringList{"-g", geom, thumbPath});
        }
    }
}

void HyprlandController::updateThumbnails()
{
    QString thumbDir = "/tmp/titan-thumbs";
    bool anyChanged = false;
    for (int i = 0; i < m_workspaces.size(); ++i) {
        QVariantMap wsObj = m_workspaces.at(i).toMap();
        QVariantList winList = wsObj.value("windows").toList();
        for (int j = 0; j < winList.size(); ++j) {
            QVariantMap winObj = winList.at(j).toMap();
            QString address = winObj.value("address").toString();
            QString cleanAddress = address;
            cleanAddress.remove("0x");
            QString thumbPath = QString("%1/%2.png").arg(thumbDir, cleanAddress);
            if (QFile::exists(thumbPath)) {
                QFileInfo fi(thumbPath);
                QString uri = "file://" + thumbPath + "?v=" + QString::number(fi.lastModified().toMSecsSinceEpoch());
                if (winObj.value("thumbnail").toString() != uri) {
                    winObj["thumbnail"] = uri;
                    winList[j] = winObj;
                    anyChanged = true;
                }
            }
        }
        if (anyChanged) {
            wsObj["windows"] = winList;
            m_workspaces[i] = wsObj;
        }
    }
    if (anyChanged) {
        emit stateChanged();
    }
}
