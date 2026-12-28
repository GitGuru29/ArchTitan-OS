#include "audiocontroller.h"
#include "bluetoothcontroller.h"
#include "controlcentercontroller.h"
#include "mpriscontroller.h"
#include "networkcontroller.h"
#include "nightlightcontroller.h"
#include "notificationserver.h"
#include "systemcontroller.h"

#include <QDir>
#include <QFile>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

class Polling : public QObject
{
    Q_OBJECT
    QTemporaryDir home;

    void writeExecutable(const QString &name, const QByteArray &script)
    {
        QFile file(home.filePath(name));
        QVERIFY(file.open(QFile::WriteOnly | QFile::Truncate));
        QCOMPARE(file.write(script), script.size());
        file.close();
        QVERIFY(QFile::setPermissions(file.fileName(),
                                      QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    }

    QString readLog() const
    {
        QFile file(home.filePath("calls.log"));
        if (!file.open(QFile::ReadOnly)) return {};
        return QString::fromUtf8(file.readAll());
    }

    void clearLog() const
    {
        QFile file(home.filePath("calls.log"));
        if (file.open(QFile::WriteOnly | QFile::Truncate)) {
            file.close();
        }
    }

    void installStandardHelpers()
    {
        writeExecutable("wpctl", R"(#!/bin/sh
printf 'wpctl %s\n' "$*" >>"$HOME/calls.log"
if [ "$1" = "get-volume" ]; then
    printf 'Volume: 0.72\n'
elif [ "$1" = "status" ]; then
    printf 'Audio\n └─ Sinks:\n *  42. Built-in Audio Analog Stereo [vol: 0.72]\n'
fi
)");
        writeExecutable("nmcli", R"(#!/bin/sh
printf 'nmcli %s\n' "$*" >>"$HOME/calls.log"
if [ "$1" = "radio" ] && [ "$2" = "wifi" ]; then
    printf 'enabled\n'
elif [ "$3" = "DEVICE,TYPE,STATE,CONNECTION" ]; then
    printf 'wlan0:wifi:connected:Studio\:Net\n'
elif [ "$3" = "IN-USE,SSID,SIGNAL,SECURITY" ]; then
    printf '*:Studio\:Net:82:WPA2\n'
fi
)");
        writeExecutable("bluetoothctl", R"(#!/bin/sh
printf 'bluetoothctl %s\n' "$*" >>"$HOME/calls.log"
if [ "$1" = "show" ]; then
    printf 'Controller 00:11:22:33:44:55\n\tPowered: yes\n'
elif [ "$1" = "devices" ] && [ "$2" = "Connected" ]; then
    printf 'Device AA:BB:CC:DD:EE:FF WH-1000XM5\n'
fi
)");
        writeExecutable("pgrep", R"(#!/bin/sh
printf 'pgrep %s\n' "$*" >>"$HOME/calls.log"
exit 1
)");
        writeExecutable("rfkill", R"(#!/bin/sh
printf 'rfkill %s\n' "$*" >>"$HOME/calls.log"
printf '0: phy0: Wireless LAN\n\tSoft blocked: no\n\tHard blocked: no\n'
)");
        writeExecutable("gsettings", R"(#!/bin/sh
printf 'gsettings %s\n' "$*" >>"$HOME/calls.log"
printf "'prefer-dark'\n"
)");
        writeExecutable("playerctl", R"(#!/bin/sh
for arg in "$@"; do
    if [ "$arg" = "--follow" ]; then
        exec /bin/sleep 60
    fi
done
exit 1
)");
    }

private slots:
    void initTestCase()
    {
        QCoreApplication::setOrganizationName(QStringLiteral("ArchTitan"));
        QCoreApplication::setOrganizationDomain(QStringLiteral("archtitan.org"));
        QVERIFY(home.isValid());
        const QByteArray dir = home.path().toUtf8();
        for (const auto key : {"HOME", "XDG_RUNTIME_DIR", "XDG_CONFIG_HOME",
                               "XDG_CACHE_HOME", "XDG_DATA_HOME", "PATH"}) {
            qputenv(key, dir);
        }
        QDir(home.path()).mkdir("archtitan");
        QVERIFY(QFile::copy(QStringLiteral("airootfs/etc/skel/.config/archtitan/theme.json"),
                            home.filePath(QStringLiteral("archtitan/theme.json"))));
        installStandardHelpers();
    }

    void idleOpenCloseAndLazyLoaders()
    {
        SystemController systemCtrl;
        ControlCenterController ccCtrl;
        NetworkController netCtrl;
        BluetoothController btCtrl;
        AudioController audioCtrl;
        NightLightController nightCtrl;
        NotificationServer notifServer;
        MprisController mprisCtrl;

        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("airootfs/usr/lib/qt6/qml"));
        auto *ctx = engine.rootContext();
        ctx->setContextProperty("systemCtrl", &systemCtrl);
        ctx->setContextProperty("ccCtrl", &ccCtrl);
        ctx->setContextProperty("networkCtrl", &netCtrl);
        ctx->setContextProperty("bluetoothCtrl", &btCtrl);
        ctx->setContextProperty("btCtrl", &btCtrl);
        ctx->setContextProperty("audioCtrl", &audioCtrl);
        ctx->setContextProperty("nightLightCtrl", &nightCtrl);
        ctx->setContextProperty("notifServer", &notifServer);
        ctx->setContextProperty("notifModel", notifServer.model());
        ctx->setContextProperty("mprisCtrl", &mprisCtrl);

        engine.load(QUrl(QStringLiteral("qrc:/quicksettings/qml/QuickSettingsWindow.qml")));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().first());
        QVERIFY(window);

        auto *wifiLoader = window->findChild<QObject *>(QStringLiteral("wifiDrawerLoader"));
        auto *inboxLoader = window->findChild<QObject *>(QStringLiteral("inboxDrawerLoader"));
        auto *calLoader = window->findChild<QObject *>(QStringLiteral("calendarDrawerLoader"));
        auto *audioOutLoader = window->findChild<QObject *>(QStringLiteral("audioOutputsLoader"));
        QVERIFY(wifiLoader && inboxLoader && calLoader && audioOutLoader);

        // Wait past the fastest (2s) polling timer while closed -> 0 helper spawns.
        QTest::qWait(2400);
        QCOMPARE(readLog(), QString());
        QCOMPARE(wifiLoader->property("active").toBool(), false);
        QCOMPARE(inboxLoader->property("active").toBool(), false);
        QCOMPARE(calLoader->property("active").toBool(), false);
        QCOMPARE(audioOutLoader->property("active").toBool(), false);
        QVERIFY(wifiLoader->property("item").value<QObject *>() == nullptr);

        // Open drawer -> controllers wake up asynchronously and update state.
        QVERIFY(QMetaObject::invokeMethod(window, "openDrawer"));
        QTRY_COMPARE(netCtrl.wifiEnabled(), true);
        QTRY_COMPARE(netCtrl.ssid(), QStringLiteral("Studio:Net"));
        QTRY_COMPARE(btCtrl.powered(), true);
        QTRY_COMPARE(btCtrl.statusText(), QStringLiteral("WH-1000XM5"));
        QTRY_COMPARE(audioCtrl.sinkVolume(), 72);
        QVERIFY(wifiLoader->property("item").value<QObject *>() == nullptr);
        QVERIFY(calLoader->property("item").value<QObject *>() == nullptr);

        // Lazy Wi-Fi drawer activates scan only when opened.
        window->setProperty("showWifiPage", true);
        QTRY_VERIFY(wifiLoader->property("item").value<QObject *>() != nullptr);
        QTRY_COMPARE(netCtrl.wifiList().size(), 1);
        QCOMPARE(netCtrl.wifiList().first().toMap().value(QStringLiteral("ssid")).toString(),
                 QStringLiteral("Studio:Net"));

        // Lazy Calendar drawer initializes Add Event form cleanly on creation.
        window->setProperty("showWifiPage", false);
        window->setProperty("calendarOpenAddForm", true);
        window->setProperty("showCalendarPage", true);
        QTRY_VERIFY(calLoader->property("item").value<QObject *>() != nullptr);
        QObject *calItem = calLoader->property("item").value<QObject *>();
        QCOMPARE(calItem->property("showForm").toBool(), true);

        // Close drawer -> lazy drawers unload and timers stay silent for >3s.
        QVERIFY(QMetaObject::invokeMethod(window, "closeDrawer"));
        QTRY_COMPARE(wifiLoader->property("active").toBool(), false);
        QTRY_COMPARE(calLoader->property("active").toBool(), false);
        QTest::qWait(300);
        clearLog();
        QTest::qWait(3300);
        QCOMPARE(readLog(), QString());

        // Slow/cancelled query must never overwrite newer cached radio state.
        writeExecutable("nmcli", R"(#!/bin/sh
printf 'nmcli-slow %s\n' "$*" >>"$HOME/calls.log"
/bin/sleep 0.5
printf 'disabled\n'
)");
        QVERIFY(QMetaObject::invokeMethod(window, "openDrawer"));
        QTest::qWait(100);
        QVERIFY(QMetaObject::invokeMethod(window, "closeDrawer"));
        QTest::qWait(650);
        QCOMPARE(netCtrl.wifiEnabled(), true);
        QCOMPARE(netCtrl.ssid(), QStringLiteral("Studio:Net"));
    }
};

QTEST_MAIN(Polling)
#include "polling.moc"

