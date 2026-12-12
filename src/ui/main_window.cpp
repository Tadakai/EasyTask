#include "ui/main_window.h"

#include "ui/control_panel.h"
#include "ui/program_panel.h"
#include "ui/steps_panel.h"

#include <QCheckBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QTimer>

namespace easytask {

MainWindow::MainWindow(const QString& configPath, const QString& screenTitle)
    : session_(configPath, screenTitle), title_(screenTitle), recordShortcut_(new QShortcut(this)),
      playShortcut_(new QShortcut(this)) {
    setWindowTitle(QStringLiteral("EasyTask"));
    buildLayout();
    connect(recordShortcut_, &QShortcut::activated, this, [this] { session_.toggleRecording(); });
    connect(playShortcut_, &QShortcut::activated, this, [this] { session_.togglePlayback(); });
    connect(&session_, &MacroSession::statusChanged, status_, &QLabel::setText);
    connect(&session_, &MacroSession::settingsChanged, this, &MainWindow::showSettings);
    connect(&session_, &MacroSession::hotkeysChanged, this, &MainWindow::showHotkeys);
    connect(&session_, &MacroSession::failed, this, [this](const QString& message) {
        // Queued, so a modal box never runs inside the code that reported the problem.
        QTimer::singleShot(0, this,
                           [this, message] { QMessageBox::warning(this, "EasyTask", message); });
    });
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &MainWindow::updateClocks);
    timer->start(50);
    showSettings();
    session_.restore();
}

MainWindow::~MainWindow() {
    session_.disconnect();
    session_.screen().player().disconnect();
    // The panels use the session, so they must go before the members are destroyed.
    delete takeCentralWidget();
}

void MainWindow::buildLayout() {
    auto* central = new QWidget;
    auto* row = new QHBoxLayout(central);
    auto* left = new QVBoxLayout;
    program_ = new ProgramPanel(session_);
    control_ = new ControlPanel(session_);
    clock_ = new ClockView;
    floating_ = new QCheckBox(tr("Clock in a separate window"));
    floating_->setObjectName("floatingClock");
    status_ = new QLabel(tr("Start with step 1."));
    status_->setWordWrap(true);
    left->addWidget(program_);
    left->addWidget(control_);
    left->addWidget(clock_);
    left->addWidget(floating_);
    left->addWidget(status_);
    left->addStretch();
    row->addLayout(left);
    row->addWidget(new StepsPanel(session_), 1);
    setCentralWidget(central);
    connect(floating_, &QCheckBox::toggled, this, &MainWindow::showFloatingClock);
}

void MainWindow::showSettings() {
    const Settings& s = session_.settings();
    program_->showSettings();
    control_->showSettings();
    floating_->setChecked(s.floatingClock);
    showHotkeys();
}

void MainWindow::showHotkeys() {
    const Settings& s = session_.settings();
    recordShortcut_->setKey(QKeySequence(s.recordKey));
    playShortcut_->setKey(QKeySequence(s.playKey));
}

void MainWindow::showFloatingClock(bool visible) {
    session_.settings().floatingClock = visible;
    if (!visible) {
        floatingClock_.reset();
        return;
    }
    if (!floatingClock_) {
        floatingClock_ = std::make_unique<ClockView>();
        floatingClock_->setWindowTitle(tr("EasyTask clock"));
        // Not every compositor honors this hint.
        floatingClock_->setWindowFlag(Qt::WindowStaysOnTopHint);
        // Queued: unchecking destroys the clock, which must not happen while it closes.
        connect(
            floatingClock_.get(), &ClockView::closed, this,
            [this] { floating_->setChecked(false); }, Qt::QueuedConnection);
        floatingClock_->show();
    }
}

void MainWindow::updateClocks() {
    const Stopwatch& recording = session_.recordingClock();
    const Stopwatch& playback = session_.playbackClock();
    clock_->setTimes(recording.elapsed(), playback.elapsed());
    if (floatingClock_) {
        floatingClock_->setTimes(recording.elapsed(), playback.elapsed());
    }
    if (!session_.screen().isOpen()) {
        return;
    }
    QString suffix;
    if (recording.running()) {
        suffix = tr("recording %1").arg(formatDuration(recording.elapsed()).chopped(2));
    } else if (playback.running()) {
        suffix = tr("running %1").arg(formatDuration(playback.elapsed()).chopped(2));
    }
    title_.show(suffix);
}

void MainWindow::closeEvent(QCloseEvent* event) {
    session_.persist();
    floatingClock_.reset();
    session_.screen().close();
    QMainWindow::closeEvent(event);
}

} // namespace easytask
