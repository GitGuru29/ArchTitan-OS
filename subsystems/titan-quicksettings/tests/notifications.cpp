#include "notificationserver.h"
#include "shellcontroller.h"

#include <QAbstractItemModelTester>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickView>
#include <QQmlContext>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

class Notifications : public QObject
{
    Q_OBJECT
    NotificationServer server;
    QTemporaryDir home;

    uint send(const QString &summary, uint replace = 0, int timeout = 0,
              const QString &app = "Downloads", const QString &body = {})
    {
        return server.Notify(app, replace, {}, summary, body, {}, {}, timeout);
    }

    static QQuickItem *child(QQuickItem *parent, const QString &name)
    {
        if (parent->objectName() == name) return parent;
        for (auto *item : parent->childItems())
            if (auto *found = child(item, name)) return found;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        QVERIFY(home.isValid());
        qputenv("XDG_CONFIG_HOME", home.path().toUtf8());
        qputenv("TITAN_NOTIF_STATE_PATH", home.filePath("titan-notifications.json").toUtf8());
        QDir(home.path()).mkdir("archtitan");
        QVERIFY(QFile::copy("airootfs/etc/skel/.config/archtitan/theme.json",
                            home.filePath("archtitan/theme.json")));
    }

    void cleanup()
    {
        server.clearAll();
        server.setDndActive(false);
        QCOMPARE(server.model()->payloadBytes(), 0);
    }

    void replaceAndClose()
    {
        auto *model = server.model();
        QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy closed(&server, &NotificationServer::NotificationClosed);
        const uint id = send("0");
        QVERIFY(id > 0);
        QSignalSpy counts(&server, &NotificationServer::totalCountChanged);
        QSignalSpy inserted(model, &NotificationModel::rowsInserted);
        for (int i = 1; i < 1000; ++i)
            QCOMPARE(send(QString::number(i), id), id);
        QCOMPARE(model->rowCount(), 1);
        QCOMPARE(model->totalCount(), 1);
        QCOMPARE(model->data(model->index(0), NotificationModel::SummaryRole).toString(), "999");
        QCOMPARE(counts.size(), 0);
        QCOMPARE(inserted.size(), 0);
        server.CloseNotification(id);
        server.CloseNotification(id);
        QCOMPARE(model->totalCount(), 0);
        QCOMPARE(model->rowCount(), 0);
        QCOMPARE(closed.size(), 1);
        QCOMPARE(closed.first(), QVariantList({id, 3u}));
    }

    void groupsAndDismissals()
    {
        auto *model = server.model();
        QAbstractItemModelTester tester(model, QAbstractItemModelTester::FailureReportingMode::QtTest);
        QSignalSpy closed(&server, &NotificationServer::NotificationClosed);
        const auto a = send("one");
        const auto b = send("two");
        const auto c = send("three", 0, 0, "Mail");
        server.toggleExpanded(1);
        QCOMPARE(send("changed", a), a);
        const auto group = model->index(1);
        QVERIFY(model->data(group, NotificationModel::ExpandedRole).toBool());
        QCOMPARE(model->data(group, NotificationModel::IdRole).toUInt(), b);
        QCOMPARE(model->data(group, NotificationModel::ItemsRole).toList().last().toMap()["summary"], "changed");
        send("moved", a, 0, "Mail");
        QCOMPARE(model->rowCount(), 2);
        QCOMPARE(server.totalCount(), 3);
        QVERIFY(closed.isEmpty());
        server.dismissAt(0);
        QCOMPARE(closed.size(), 2);
        QCOMPARE(closed.at(0), QVariantList({a, 2u}));
        QCOMPARE(closed.at(1), QVariantList({c, 2u}));
        server.clearAll();
        QCOMPARE(closed.last(), QVariantList({b, 2u}));
        QCOMPARE(closed.size(), 3);
    }

    void deadlineReplacement()
    {
        QSignalSpy closed(&server, &NotificationServer::NotificationClosed);
        const auto id = send("temporary", 0, 20);
        send("keep", id, 0);
        const auto second = send("expires", 0, 40);
        QTRY_COMPARE(closed.size(), 1);
        QCOMPARE(closed.first(), QVariantList({second, 1u}));
        QVERIFY(server.model()->find(id));
        send("expires again", id, 20);
        QTRY_COMPARE(server.totalCount(), 0);
        QCOMPARE(closed.last(), QVariantList({id, 1u}));
        const auto third = send("dismiss", 0, 20);
        server.dismiss(third);
        QTest::qWait(50);
        QCOMPARE(closed.size(), 3);
        QCOMPARE(closed.last(), QVariantList({third, 2u}));
    }

    void quietInboxAndActions()
    {
        QSignalSpy popups(&server, &NotificationServer::popupRequested);
        QSignalSpy invoked(&server, &NotificationServer::ActionInvoked);
        QSignalSpy closed(&server, &NotificationServer::NotificationClosed);
        server.toggleDnd();
        const uint id = server.Notify("Chat", 0, {}, "Hello", {}, {"read", "Mark read", "dangling"},
                                      {{"resident", true}}, -1);
        server.addNotification("Chat", "Second", {});
        QCOMPARE(server.totalCount(), 2);
        QCOMPARE(popups.size(), 0);
        server.invokeAction(id, "dangling");
        QVERIFY(invoked.isEmpty());
        server.invokeAction(id, "read");
        QCOMPARE(invoked.first(), QVariantList({id, "read"}));
        QVERIFY(closed.isEmpty());
        server.toggleDnd();
        server.Notify("Chat", id, {}, "New", {}, {"default", ""}, {}, 0);
        QCOMPARE(popups.size(), 1);
        server.invokeAction(id, "read");
        server.invokeAction(id, "default");
        server.invokeAction(id, "default");
        QCOMPARE(invoked.size(), 2);
        QCOMPARE(closed.size(), 1);
        QCOMPARE(closed.first(), QVariantList({id, 2u}));
    }

    void historyLimits()
    {
        auto *model = server.model();
        const uint first = send("first");
        const uint stale = send("oldest", 0, 0, "Other");
        for (int i = 2; i < NotificationModel::MaxItems; ++i) send("next");
        send("still active", first);
        QSignalSpy closed(&server, &NotificationServer::NotificationClosed);
        QObject monitor;
        connect(model, &NotificationModel::totalCountChanged, &monitor, [model] {
            QVERIFY(model->totalCount() <= NotificationModel::MaxItems);
            QVERIFY(model->payloadBytes() <= NotificationModel::MaxPayloadBytes);
        });
        send("newest");
        QCOMPARE(closed.first(), QVariantList({stale, 4u}));
        QVERIFY(model->find(first));
        for (int i = 0; i < 5000; ++i) {
            send("unrelated", 0, 0, QString::number(i));
            QVERIFY(server.totalCount() <= NotificationModel::MaxItems);
        }
        QCOMPARE(model->rowCount(), NotificationModel::MaxItems);
        server.clearAll();
        const QString large(100000, 'x');
        const QStringList actions(100, "action");
        for (int i = 0; i < 150; ++i) {
            uint id = server.Notify(large, 0, large, large, large, actions, {}, 60000);
            QVERIFY(model->payloadBytes() <= NotificationModel::MaxPayloadBytes);
            QVERIFY(model->find(id));
            QCOMPARE(model->find(id)->body.size(), 4096);
            QCOMPARE(model->find(id)->actions.size(), 8);
        }
        QVERIFY(server.totalCount() < NotificationModel::MaxItems);
        QVERIFY(server.totalCount() > 1);
    }

    void busProtocol()
    {
        // Run only on the private bus provided by CTest.
        auto bus = QDBusConnection::sessionBus();
        QVERIFY(bus.isConnected());
        auto call = [&](const QString &name, const QVariantList &args) {
            auto message = QDBusMessage::createMethodCall("org.freedesktop.Notifications",
                "/org/freedesktop/Notifications", "org.freedesktop.Notifications", name);
            message.setArguments(args);
            return bus.call(message, QDBus::BlockWithGui, 2000);
        };
        QVariantList args{"Test", 0u, "", "Initial", "", QStringList{}, QVariantMap{}, 0};
        auto reply = call("Notify", args);
        QCOMPARE(reply.type(), QDBusMessage::ReplyMessage);
        const uint id = reply.arguments().first().toUInt();
        QVERIFY(id);
        args[1] = id;
        args[3] = "Updated";
        QCOMPARE(call("Notify", args).arguments().first().toUInt(), id);
        QCOMPARE(server.totalCount(), 1);
        const auto inspect = QDBusMessage::createMethodCall("org.freedesktop.Notifications",
            "/org/freedesktop/Notifications", "org.freedesktop.DBus.Introspectable", "Introspect");
        const auto xml = bus.call(inspect).arguments().first().toString();
        QVERIFY(xml.contains("ActionInvoked"));
        QVERIFY(!xml.contains("invokeAction"));
        QCOMPARE(call("CloseNotification", {id}).type(), QDBusMessage::ReplyMessage);
        QCOMPARE(server.totalCount(), 0);
        QCOMPARE(call("CloseNotification", {id}).type(), QDBusMessage::ErrorMessage);
    }

    void popup()
    {
        ShellController shell;
        QQmlApplicationEngine engine;
        engine.rootContext()->setContextProperty("shell", &shell);
        engine.rootContext()->setContextProperty("notifServer", &server);
        engine.rootContext()->setContextProperty("notifModel", server.model());
        engine.load(QUrl("qrc:/qml/ShellRoot.qml"));
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *host = engine.rootObjects().first()->property("popup").value<QObject *>();
        QVERIFY(host);
        auto window = [host] { return qobject_cast<QQuickWindow *>(host->property("object").value<QObject *>()); };
        const uint first = send("Progress");
        QTRY_VERIFY(window() && window()->isVisible());
        auto *original = window();
        QVERIFY(original->flags().testFlag(Qt::WindowDoesNotAcceptFocus));
        send("Updated", first);
        QCOMPARE(window(), original);
        const uint second = send("Mail");
        send("Another update", first);
        QCOMPARE(window()->property("notificationId").toUInt(), second);
        server.CloseNotification(second);
        QTRY_VERIFY_WITH_TIMEOUT(!window(), 500);
        send("Done", first);
        QVERIFY(!window());
        send("Another alert");
        QTRY_VERIFY(window());
        server.setDndActive(true);
        QTRY_VERIFY_WITH_TIMEOUT(!window(), 500);
        send("Quiet");
        QVERIFY(!window());
        QCOMPARE(server.totalCount(), 3);
    }

    void inbox()
    {
        QSignalSpy invoked(&server, &NotificationServer::ActionInvoked);
        const uint older = server.Notify("Mail", 0, {}, "First message", "Body",
                                         {"read", "Mark as read"}, {}, 0);
        send("Second message", 0, 0, "Mail");
        QQuickView view;
        view.rootContext()->setContextProperty("notifServer", &server);
        view.rootContext()->setContextProperty("notifModel", server.model());
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.setColor(QColor("#141523")); // tdl-allow: match the panel behind the translucent inbox.
        view.resize(560, 460);
        view.setSource(QUrl::fromLocalFile(QFileInfo("subsystems/titan-quicksettings/qml/components/TitanInboxView.qml").absoluteFilePath()));
        QCOMPARE(view.status(), QQuickView::Ready);
        view.show();
        QVERIFY(QTest::qWaitForWindowExposed(&view));
        auto click = [&](const QString &name) {
            QTRY_VERIFY(child(view.rootObject(), name));
            auto *button = child(view.rootObject(), name);
            QVERIFY(button->isVisible());
            QTest::mouseClick(&view, Qt::LeftButton, {}, button->mapToScene(button->boundingRect().center()).toPoint());
        };
        click("expandGroup");
        const auto path = qEnvironmentVariable("TITAN_TEST_SCREENSHOTS");
        if (!path.isEmpty()) {
            QTest::qWait(100);
            QVERIFY(view.grabWindow().save(path + "/inbox.png"));
        }
        click("notificationAction");
        QCOMPARE(invoked.size(), 1);
        QCOMPARE(invoked.first(), QVariantList({older, "read"}));
        QCOMPARE(server.totalCount(), 1);
        click("dismissGroup");
        QCOMPARE(server.totalCount(), 0);
    }

    void waybarStateFile()
    {
        auto readState = [&]() -> QJsonObject {
            QFile f(home.filePath("titan-notifications.json"));
            if (!f.open(QIODevice::ReadOnly)) return {};
            return QJsonDocument::fromJson(f.readAll()).object();
        };

        const uint id = send("Alert", 0, 0, "Mail", "Check inbox");
        QVERIFY(id > 0);
        QTRY_COMPARE(readState().value("count").toInt(), 1);
        QCOMPARE(readState().value("alt").toString(), "notification");
        QCOMPARE(readState().value("dnd").toBool(), false);

        server.setDndActive(true);
        QTRY_COMPARE(readState().value("alt").toString(), "dnd-notification");
        QCOMPARE(readState().value("dnd").toBool(), true);

        server.clearAll();
        QTRY_COMPARE(readState().value("alt").toString(), "dnd-none");
        QCOMPARE(readState().value("count").toInt(), 0);

        server.setDndActive(false);
        QTRY_COMPARE(readState().value("alt").toString(), "none");
        QCOMPARE(readState().value("dnd").toBool(), false);
    }
};

QTEST_MAIN(Notifications)
#include "notifications.moc"
