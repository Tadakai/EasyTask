#include "ui/main_window.h"
#include "ui/program_panel.h"
#include "ui/step_editor.h"
#include "ui/theme.h"

#include <QCheckBox>
#include <QComboBox>
#include <QListWidget>
#include <QPushButton>
#include <QStandardPaths>
#include <QtTest>

using namespace easytask;

/// Needs a display; the cases that open a screen also need Xephyr.
class TestUi : public QObject {
    Q_OBJECT

    QTemporaryDir directory_;
    std::unique_ptr<MainWindow> window_;

    QString config() const { return directory_.filePath("session.json"); }
    MacroSession& session() { return window_->session(); }

    void openScreen() {
        if (QStandardPaths::findExecutable("Xephyr").isEmpty()) {
            QSKIP("needs Xephyr");
        }
        session().openProgram({"sleeper", "sleep 30", {}, {}});
        QVERIFY(session().screen().isOpen());
    }

private slots:
    void initTestCase() {
        if (qEnvironmentVariableIsEmpty("DISPLAY")) {
            QSKIP("needs a display");
        }
    }

    void init() {
        QFile::remove(config());
        window_ = std::make_unique<MainWindow>(config(), "EasyTask ui test");
    }

    void cleanup() { window_.reset(); }

    void usesADarkTheme() {
        applyDarkTheme(*qApp);
        QVERIFY(QApplication::palette().color(QPalette::Window).lightness() < 64);
        QVERIFY(QApplication::palette().color(QPalette::WindowText).lightness() > 192);
    }

    void enablesOnlyTheButtonsThatApply() {
        auto* deleteButton = window_->findChild<QPushButton*>("Delete");
        auto* up = window_->findChild<QPushButton*>("Move up");
        QVERIFY(!deleteButton->isEnabled());
        session().insertStep(WaitStep{1}, std::nullopt);
        QVERIFY(deleteButton->isEnabled());
        QVERIFY(!up->isEnabled());
        session().clearSteps();
        QVERIFY(!deleteButton->isEnabled());
    }

    void addsAStepThroughTheEditor() {
        window_->findChild<QPushButton*>("Add wait")->click();
        auto* editor = window_->findChild<StepEditor*>();
        QVERIFY(editor != nullptr);
        QVERIFY(session().busy());
        editor->accept();
        QCOMPARE(session().steps().size(), 1U);
        QCOMPARE(window_->findChild<QListWidget*>()->count(), 1);
        QVERIFY(!session().busy());
    }

    void keepsAnUnreadableSessionWithoutABackup() {
        const QString path = directory_.filePath("broken.json");
        QFile broken(path);
        QVERIFY(broken.open(QIODevice::WriteOnly));
        broken.write("{broken");
        broken.close();
        // A directory with content where the backup goes makes the copy fail.
        QVERIFY(QDir().mkpath(path + ".bak/occupied"));
        MacroSession session(path, "EasyTask ui test");
        session.restore();
        session.persist();
        QVERIFY(broken.open(QIODevice::ReadOnly));
        QCOMPARE(broken.readAll(), QByteArray("{broken"));
    }

    void editsTheListAndRestoresIt() {
        session().insertStep(WaitStep{1}, std::nullopt);
        session().insertStep(ClickStep{}, std::nullopt);
        session().moveStep(1, -1);
        QVERIFY(std::holds_alternative<ClickStep>(session().steps().front()));
        session().removeStep(0);
        window_ = std::make_unique<MainWindow>(config(), "EasyTask ui test");
        QCOMPARE(session().steps().size(), 1U);
    }

    void changingAHotkeyKeepsTypedText() {
        auto* program = window_->findChild<LazyComboBox*>();
        program->setEditText("typed command");
        auto* recordKey = window_->findChild<QComboBox*>("recordKey");
        recordKey->setCurrentText("F8");
        emit recordKey->activated(recordKey->currentIndex());
        QCOMPARE(program->currentText(), QStringLiteral("typed command"));
        QCOMPARE(session().settings().recordKey, QStringLiteral("F8"));
    }

    void closingTheFloatingClockUnchecksIt() {
        auto* checkBox = window_->findChild<QCheckBox*>("floatingClock");
        checkBox->setChecked(true);
        const auto windows = QApplication::topLevelWidgets();
        const auto clock = std::find_if(windows.begin(), windows.end(), [](QWidget* widget) {
            return widget->windowTitle() == "EasyTask clock";
        });
        QVERIFY(clock != windows.end());
        (*clock)->close();
        QTRY_VERIFY(!checkBox->isChecked());
    }

    void closingTheWindowWhilePickingIsSafe() {
        openScreen();
        window_->findChild<QPushButton*>("Add click")->click();
        window_->findChild<QPushButton*>("pick")->click();
        window_.reset();
    }

    void recordsWithTheHotkey() {
        openScreen();
        auto& player = session().screen().player();
        const std::vector<Step> input{KeyStep{"F9", 1}, ClickStep{MouseButton::Left, 9, 9, 1}};
        QVERIFY(!session().screen().play(input, {1, 0}));
        QSignalSpy finished(&player, &ScreenPlayer::finished);
        QVERIFY(finished.wait(5000));
        QTRY_VERIFY(session().recording());
        session().toggleRecording();
        QCOMPARE(session().steps().size(), 1U);
        const auto& recording = std::get<RecordingStep>(session().steps().front());
        QVERIFY(recording.events.size() >= 2);
        QVERIFY(recording.duration > 0);
    }

    void runsAndTimesTheMacro() {
        openScreen();
        session().insertStep(WaitStep{0.3}, std::nullopt);
        session().settings().repeats = 1;
        session().togglePlayback();
        QVERIFY(session().playing());
        QTRY_VERIFY_WITH_TIMEOUT(!session().playing(), 5000);
        QVERIFY(session().playbackClock().elapsed() >= 0.3);
    }

    void stopsAnEndlessMacro() {
        openScreen();
        session().insertStep(AutoClickStep{MouseButton::Left, 5, 5, 10, RepeatMode::UntilStopped},
                             std::nullopt);
        session().togglePlayback();
        QTest::qWait(200);
        session().togglePlayback();
        QTRY_VERIFY(!session().playing());
    }
};

QTEST_MAIN(TestUi)
#include "test_ui.moc"
