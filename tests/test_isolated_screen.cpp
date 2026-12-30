#include "x11/isolated_screen.h"
#include "x11/window_title.h"

#include <QStandardPaths>
#include <QtTest>

#include <signal.h> // NOLINT(modernize-deprecated-headers): POSIX kill
#include <unistd.h>

using namespace easytask;

/// Needs a running X or XWayland display and Xephyr; skipped otherwise.
class TestIsolatedScreen : public QObject {
    Q_OBJECT

    std::unique_ptr<IsolatedScreen> screen_;
    std::vector<InputEvent> captured_;

    long captured(EventType type) const {
        return std::count_if(captured_.begin(), captured_.end(),
                             [&](const InputEvent& event) { return event.type == type; });
    }

    void playAndWait(std::vector<Step> steps) {
        QSignalSpy finished(&screen_->player(), &ScreenPlayer::finished);
        const auto error = screen_->play(std::move(steps), {1, 0});
        QVERIFY2(!error, qPrintable(error.value_or(QString())));
        QVERIFY(finished.wait(5000));
        QTest::qWait(100);
    }

private slots:
    void initTestCase() {
        if (qEnvironmentVariableIsEmpty("DISPLAY") ||
            QStandardPaths::findExecutable("Xephyr").isEmpty()) {
            QSKIP("needs a display and Xephyr");
        }
    }

    void init() {
        screen_ = std::make_unique<IsolatedScreen>("EasyTask test screen");
        const auto error = screen_->open({640, 480});
        QVERIFY2(!error, qPrintable(error.value_or(QString())));
        captured_.clear();
        connect(screen_.get(), &IsolatedScreen::inputCaptured, this,
                [this](const CapturedInput& input) { captured_.push_back(input.event); });
    }

    void cleanup() { screen_.reset(); }

    void remembersItsSize() { QCOMPARE(screen_->size(), QSize(640, 480)); }

    void capturesWhatIsPlayed() {
        playAndWait({ClickStep{MouseButton::Left, 100, 50, 2}, KeyStep{"a", 1}});
        QCOMPARE(captured(EventType::ButtonPress), 2);
        QCOMPARE(captured(EventType::KeyPress), 1);
        QCOMPARE(captured_.back().x, 100);
    }

    void reportsAnUnknownKey() {
        QVERIFY(screen_->play({KeyStep{"no_such_key", 1}}, {1, 0}).has_value());
    }

    void picksAPoint() {
        QVERIFY(screen_->beginPointPick());
        playAndWait({ClickStep{MouseButton::Left, 33, 44, 1}});
        QCOMPARE(screen_->pollPointPick(), std::optional<QPoint>(QPoint(33, 44)));
    }

    void appliesAKeyboardLayout() {
        if (QStandardPaths::findExecutable("setxkbmap").isEmpty()) {
            QSKIP("needs setxkbmap");
        }
        const int usCode = screen_->keyCode("a");
        QVERIFY(screen_->setKeyboard({"fr", {}}));
        QVERIFY(screen_->keyCode("a") != usCode);
    }

    void launchesProgramsInside() {
        QTemporaryDir directory;
        const QString file = directory.filePath("env");
        const QString command =
            QStringLiteral("sh -c \"echo $DISPLAY $WAYLAND_DISPLAY > %1\"").arg(file);
        QVERIFY(!screen_->launch(command, {}));
        QTRY_VERIFY(QFileInfo(file).size() > 0);
        QFile output(file);
        QVERIFY(output.open(QIODevice::ReadOnly));
        QVERIFY(output.readAll().endsWith("easytask-no-wayland\n"));
    }

    void stopsProgramsLeftByAnExitedLauncher_data() {
        QTest::addColumn<bool>("serverDies");
        QTest::newRow("screen closed") << false;
        QTest::newRow("window closed by the user") << true;
    }

    void stopsProgramsLeftByAnExitedLauncher() {
        QFETCH(bool, serverDies);
        QTemporaryDir directory;
        QFile output(directory.filePath("pid"));
        const QString command =
            QStringLiteral("sh -c \"sleep 30 & echo $! > %1\"").arg(output.fileName());
        QVERIFY(!screen_->launch(command, {}));
        QTRY_VERIFY(QFileInfo(output).size() > 0);
        QVERIFY(output.open(QIODevice::ReadOnly));
        const pid_t child = output.readAll().trimmed().toInt();
        QVERIFY(child > 0);
        if (serverDies) {
            QSignalSpy closed(screen_.get(), &IsolatedScreen::closed);
            QProcess::execute("pkill",
                              {"-KILL", "-P", QString::number(::getpid()), "-x", "Xephyr"});
            QVERIFY(closed.wait(5000));
        } else {
            screen_->close();
        }
        QTRY_VERIFY(::kill(child, 0) != 0);
    }

    void showsTextInTheWindowTitle() {
        if (QStandardPaths::findExecutable("xwininfo").isEmpty()) {
            QSKIP("needs xwininfo");
        }
        WindowTitle title("EasyTask test screen");
        title.show("running");
        QProcess tree;
        tree.start("xwininfo", {"-root", "-tree"});
        QVERIFY(tree.waitForFinished());
        QVERIFY(tree.readAllStandardOutput().contains("EasyTask test screen running"));
    }

    void reportsWhyTheServerDidNotStart() {
        const QByteArray display = qgetenv("DISPLAY");
        qputenv("DISPLAY", ":987");
        IsolatedScreen screen("EasyTask failing screen");
        const auto error = screen.open({640, 480});
        qputenv("DISPLAY", display);
        const QString reason = error.value_or(QString());
        QVERIFY2(reason.contains("cannot open host display"), qPrintable(reason));
    }

    void survivesTheServerDying() {
        QSignalSpy closed(screen_.get(), &IsolatedScreen::closed);
        QVERIFY(screen_->play({WaitStep{30}}, {0, 1}) == std::nullopt);
        QProcess::execute("pkill", {"-KILL", "-P", QString::number(::getpid()), "-x", "Xephyr"});
        QVERIFY(closed.wait(5000));
        QVERIFY(!screen_->isOpen());
        QVERIFY(screen_->keyCode("a") >= 0);
        QVERIFY(!screen_->open({640, 480}));
        QVERIFY(screen_->isOpen());
    }
};

QTEST_GUILESS_MAIN(TestIsolatedScreen)
#include "test_isolated_screen.moc"
