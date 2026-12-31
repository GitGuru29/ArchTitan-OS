#include "appiconprovider.h"
#include "hyprlandcontroller.h"
#include "spotlightcontroller.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

class Panels : public QObject {
    Q_OBJECT
    QTemporaryDir home;
    void write(const QString &name, const QByteArray &text) {
        QFile file(home.filePath(name));
        QVERIFY(file.open(QFile::WriteOnly));
        QCOMPARE(file.write(text), text.size());
    }

    void capture(QQuickWindow *window, const QString &name) {
        const auto path = qEnvironmentVariable("TITAN_TEST_SCREENSHOTS");
        if (path.isEmpty()) return;
        QTest::qWait(300);
        QVERIFY(window->grabWindow().save(path + "/" + name + ".png"));
    }

private slots:
    void initTestCase() {
        QCoreApplication::setOrganizationName(QStringLiteral("ArchTitan"));
        QCoreApplication::setOrganizationDomain(QStringLiteral("archtitan.org"));
        QVERIFY(home.isValid());
        const auto dir = home.path().toUtf8();
        for (const auto key : {"HOME", "XDG_RUNTIME_DIR", "XDG_CONFIG_HOME", "XDG_CACHE_HOME",
                               "XDG_DATA_HOME", "PATH"}) qputenv(key, dir);
        qunsetenv("HYPRLAND_INSTANCE_SIGNATURE");
        QDir(home.path()).mkdir("archtitan");
        const QDir root;
        const QString images = "airootfs/usr/share/backgrounds/archtitan/";
        write("archtitan/wallpaper", root.absoluteFilePath(images + "wallpaper.png").toUtf8());
        QFile::copy("airootfs/etc/skel/.config/archtitan/theme.json", home.filePath("archtitan/theme.json"));
        write("sample-audio.txt", "sample");
    }

    void spotlight() {
        SpotlightController controller;
        QQmlApplicationEngine engine;
        engine.addImageProvider("icon", new AppIconProvider);
        engine.rootContext()->setContextProperty("spotlight", &controller);
        engine.load(QUrl::fromLocalFile(QFileInfo("subsystems/titan-spotlight/qml/SpotlightWindow.qml").absoluteFilePath()));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window);
        window->resize(1040, 700);
        QVERIFY(QMetaObject::invokeMethod(window, "openSpotlight"));
        QTRY_VERIFY(window->isVisible() && window->activeFocusItem());
        for (char c : QByteArray("audio")) QTest::keyClick(window, c);
        QCOMPARE(controller.query(), "audio");
        QTRY_VERIFY(!controller.searchingFiles());
        const auto results = controller.results();
        QVERIFY(results.size() >= 4);
        QCOMPARE(results.at(0).toMap()["title"].toString(), "Sound");
        QCOMPARE(results.at(0).toMap()["command"].toString(), "archtitan-settings --page audio");
        QCOMPARE(results.at(1).toMap()["title"].toString(), "Switch audio output");
        QCOMPARE(results.at(2).toMap()["title"].toString(), "Mute microphone");
        QCOMPARE(results.at(3).toMap()["title"].toString(), "Open volume mixer");
        QCOMPARE(results.at(3).toMap()["command"].toString(), "pavucontrol --tab=1");
        capture(window, "spotlight");
        QTest::keyClick(window, Qt::Key_Down);
        QCOMPARE(controller.selectedIndex(), 1);
        QTest::keyClick(window, Qt::Key_I, Qt::ControlModifier);
        QTest::keyClick(window, Qt::Key_Escape);
        QTest::qWait(175);
        QVERIFY(window->isVisible());
        write("cliphist", R"(#!/bin/sh
if [ "$1" = "list" ]; then
  printf '1\talpha secret note\n2\tbeta shopping list\n'
fi
)");
        QVERIFY(QFile::setPermissions(home.filePath("cliphist"), QFile::ReadOwner | QFile::ExeOwner));
        controller.setQuery(QString());
        controller.setClipboardMode(true);
        QTRY_COMPARE(controller.results().size(), 2);
        controller.setQuery("beta");
        QCOMPARE(controller.results().size(), 1);
        QCOMPARE(controller.results().at(0).toMap()["title"].toString(), "beta shopping list");
        controller.setClipboardMode(false);
        controller.setQuery("f:sample-audio");
        QTRY_VERIFY(!controller.searchingFiles());
        QCOMPARE(controller.results().first().toMap()["title"].toString(), "sample-audio.txt");
        controller.setQuery("f:missing");
        controller.setQuery("23+19");
        QTest::qWait(150);
        QCOMPARE(controller.calcResult(), "42");
        QCOMPARE(controller.results().first().toMap()["type"].toString(), "calc");
        window->resize(360, 500);
        capture(window, "compact");
        QTest::keyClick(window, Qt::Key_Escape);
        QTRY_VERIFY(!window->isVisible());
    }

    void workspaces() {
        // Keep dispatches inside the fixture, even on a running Hyprland desktop.
        write("hyprctl", R"(#!/bin/sh
if [ "$1" = "dispatch" ]; then echo "$*" >"$HOME/action"; exit 0; fi
case "$2" in
monitors) echo '[{"id":1,"focused":true,"activeWorkspace":{"id":2},"width":3200,"height":1800,"scale":2,"x":1600}]' ;;
activewindow) echo '{"address":"0x20"}' ;;
clients) /usr/bin/cat "$HOME/clients.json" ;;
esac
)");
        QVERIFY(QFile::setPermissions(home.filePath("hyprctl"), QFile::ReadOwner | QFile::ExeOwner));
        QJsonArray clients;
        for (int id : {1, 2, 4}) {
            const int count = id == 1 ? 6 : id == 2 ? 2 : 1;
            for (int i = 0; i < count; ++i) {
                clients.append(QJsonObject{
                    {"monitor", 1}, {"workspace", QJsonObject{{"id", id}}},
                    {"address", QString("0x%1%2").arg(id).arg(i)},
                    {"class", i % 2 ? "firefox" : "kitty"},
                    {"title", QString("Test window %1").arg(i + 1)},
                    {"at", QJsonArray{1600 + i % 2 * 800, i / 2 * 300}},
                    {"size", QJsonArray{800, count > 2 ? 300 : 900}}
                });
            }
        }
        write("clients.json", QJsonDocument(clients).toJson());
        HyprlandController controller;
        QQmlApplicationEngine engine;
        engine.addImageProvider("icon", new AppIconProvider);
        engine.rootContext()->setContextProperty("hyprland", &controller);
        engine.load(QUrl::fromLocalFile(QFileInfo("subsystems/titan-workspace-hud/qml/WorkspaceHudWindow.qml").absoluteFilePath()));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto window = qobject_cast<QQuickWindow*>(engine.rootObjects().first());
        QVERIFY(window);
        window->resize(1280, 720);
        QVERIFY(QMetaObject::invokeMethod(window, "openHud"));
        QTRY_COMPARE(controller.workspaces().size(), 3);
        QCOMPARE(controller.activeWorkspace(), 2);
        const auto windows = controller.workspaces().first().toMap()["windows"].toList();
        QCOMPARE(windows.size(), 6);
        QCOMPARE(windows.at(1).toMap()["rxN"].toDouble(), 0.5);
        capture(window, "overview");
        QTest::keyClick(window, Qt::Key_Left);
        QTest::keyClick(window, Qt::Key_Down);
        for (int i = 0; i < 5; ++i) QTest::keyClick(window, Qt::Key_Right);
        QTest::keyClick(window, Qt::Key_Return);
        QTRY_VERIFY(!window->isVisible());
        QFile dispatch(home.filePath("action"));
        QTRY_VERIFY(dispatch.size() > 0);
        QVERIFY(dispatch.open(QFile::ReadOnly));
        QCOMPARE(dispatch.readAll().trimmed(), "dispatch focuswindow address:0x15");
    }
};

QTEST_MAIN(Panels)
#include "panels.moc"
