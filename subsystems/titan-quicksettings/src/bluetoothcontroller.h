#pragma once

#include "statusquery.h"

#include <QObject>
#include <QTimer>

class BluetoothController : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool powered READ powered NOTIFY poweredChanged)
    Q_PROPERTY(bool bluetoothEnabled READ powered NOTIFY poweredChanged)
    Q_PROPERTY(bool connected READ connected NOTIFY connectedChanged)
    Q_PROPERTY(QString statusText READ statusText NOTIFY statusTextChanged)
    Q_PROPERTY(QString connectedDeviceName READ statusText NOTIFY statusTextChanged)

public:
    explicit BluetoothController(QObject *parent = nullptr);

    bool powered() const { return m_powered; }
    bool connected() const { return m_connected; }
    QString statusText() const { return m_statusText; }

public slots:
    void setPanelVisible(bool visible);
    void toggleBluetooth();
    void refresh();

signals:
    void poweredChanged();
    void connectedChanged();
    void statusTextChanged();

private:
    void queryStatus();
    void setConnection(const QString &name);

    bool m_powered{false};
    bool m_connected{false};
    QString m_statusText{"Not connected"};

    StatusQuery m_statusQuery;
    QTimer *m_timer;
};
