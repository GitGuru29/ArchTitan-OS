#include "bluetoothcontroller.h"

BluetoothController::BluetoothController(QObject *parent)
    : QObject(parent)
    , m_timer(new QTimer(this))
{
    connect(m_timer, &QTimer::timeout, this, &BluetoothController::queryStatus);
}

void BluetoothController::setPanelVisible(bool visible)
{
    if (visible == m_timer->isActive()) return;
    if (visible) {
        m_timer->start(5000);
        queryStatus();
    } else {
        m_timer->stop();
        m_statusQuery.cancel();
    }
}

void BluetoothController::queryStatus()
{
    m_statusQuery.run("bluetoothctl", {"show"}, [this](int code, const QString &out) {
        if (code != 0) return;
        const bool powered = out.contains("Powered: yes", Qt::CaseInsensitive);
        if (powered != m_powered) {
            m_powered = powered;
            emit poweredChanged();
        }
        if (!powered) {
            setConnection({});
            return;
        }

        m_statusQuery.run("bluetoothctl", {"devices", "Connected"}, [this](int code, const QString &devices) {
            if (code != 0) return;
            // bluetoothctl prints "Device <address> <display name>".
            setConnection(devices.section('\n', 0, 0).section(' ', 2).trimmed());
        });
    });
}

void BluetoothController::setConnection(const QString &name)
{
    const bool connected = !name.isEmpty();
    const QString text = !m_powered ? "Off" : (connected ? name : "Not connected");
    if (m_connected != connected) {
        m_connected = connected;
        emit connectedChanged();
    }
    if (m_statusText != text) {
        m_statusText = text;
        emit statusTextChanged();
    }
}

void BluetoothController::toggleBluetooth()
{
    m_statusQuery.cancel();
    m_powered = !m_powered;
    emit poweredChanged();
    setConnection({});
    QProcess::startDetached("bluetoothctl", {"power", m_powered ? "on" : "off"});
    QTimer::singleShot(800, this, [this]() {
        if (m_timer->isActive()) queryStatus();
    });
}

void BluetoothController::refresh()
{
    queryStatus();
}
