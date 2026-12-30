#include "ui/control_panel.h"

#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>

namespace easytask {
namespace {

const QString macroFilter = QStringLiteral("EasyTask macro (*.json)");

QComboBox* keyBox() {
    auto* box = new QComboBox;
    for (int i = 1; i <= 12; ++i) {
        box->addItem(QStringLiteral("F%1").arg(i));
    }
    return box;
}

} // namespace

ControlPanel::ControlPanel(MacroSession& session, QWidget* parent)
    : QWidget(parent), session_(session), record_(new QPushButton), play_(new QPushButton),
      repeats_(new QSpinBox), forever_(new QCheckBox(tr("Forever"))), pause_(new QDoubleSpinBox),
      recordKey_(keyBox()), playKey_(keyBox()) {
    auto* grid = new QGridLayout(this);
    grid->setContentsMargins(0, 0, 0, 0);
    buildOptions(grid);
    buildActions(grid);
    connect(&session_, &MacroSession::stateChanged, this, &ControlPanel::refreshButtons);
    connect(&session_, &MacroSession::hotkeysChanged, this, &ControlPanel::refreshButtons);
    showSettings();
}

void ControlPanel::buildOptions(QGridLayout* grid) {
    repeats_->setRange(1, 1000000);
    pause_->setRange(0, 100000);
    recordKey_->setObjectName("recordKey");
    grid->addWidget(new QLabel(tr("Repeat")), 0, 0);
    grid->addWidget(repeats_, 0, 1);
    grid->addWidget(forever_, 0, 2);
    grid->addWidget(new QLabel(tr("Pause (s)")), 0, 3);
    grid->addWidget(pause_, 0, 4);
    grid->addWidget(new QLabel(tr("Record key")), 1, 0);
    grid->addWidget(recordKey_, 1, 1);
    grid->addWidget(new QLabel(tr("Run key")), 1, 3);
    grid->addWidget(playKey_, 1, 4);
    connect(repeats_, &QSpinBox::valueChanged, this, [this] { readOptions(); });
    connect(forever_, &QCheckBox::toggled, this, [this](bool endless) {
        repeats_->setEnabled(!endless);
        readOptions();
    });
    connect(pause_, &QDoubleSpinBox::valueChanged, this, [this] { readOptions(); });
    connect(recordKey_, &QComboBox::activated, this, [this] { readHotkeys(); });
    connect(playKey_, &QComboBox::activated, this, [this] { readHotkeys(); });
}

void ControlPanel::buildActions(QGridLayout* grid) {
    auto* save = new QPushButton(tr("Save macro"));
    auto* load = new QPushButton(tr("Open macro"));
    grid->addWidget(record_, 2, 0, 1, 3);
    grid->addWidget(play_, 2, 3, 1, 2);
    grid->addWidget(save, 3, 0, 1, 3);
    grid->addWidget(load, 3, 3, 1, 2);
    connect(record_, &QPushButton::clicked, this, [this] { session_.toggleRecording(); });
    connect(play_, &QPushButton::clicked, this, [this] { session_.togglePlayback(); });
    connect(save, &QPushButton::clicked, this, [this] {
        const QString path =
            QFileDialog::getSaveFileName(this, tr("Save macro"), "macro.json", macroFilter);
        if (!path.isEmpty()) {
            session_.saveAs(path);
        }
    });
    connect(load, &QPushButton::clicked, this, [this] {
        if (session_.busy()) {
            return;
        }
        const QString path = QFileDialog::getOpenFileName(this, tr("Open macro"), {}, macroFilter);
        if (!path.isEmpty()) {
            session_.loadFrom(path);
        }
    });
}

void ControlPanel::readOptions() {
    Settings& s = session_.settings();
    s.repeats = repeats_->value();
    s.repeatForever = forever_->isChecked();
    s.pauseSeconds = pause_->value();
}

void ControlPanel::readHotkeys() {
    Settings& s = session_.settings();
    s.recordKey = recordKey_->currentText();
    s.playKey = playKey_->currentText();
    if (s.recordKey == s.playKey) {
        s.playKey = s.recordKey == "F10" ? "F9" : "F10";
        playKey_->setCurrentText(s.playKey);
    }
    session_.applyHotkeys();
    session_.persist();
    emit session_.hotkeysChanged();
}

void ControlPanel::showSettings() {
    const Settings s = session_.settings();
    const QSignalBlocker blockRepeats(repeats_);
    const QSignalBlocker blockForever(forever_);
    const QSignalBlocker blockPause(pause_);
    repeats_->setValue(s.repeats);
    forever_->setChecked(s.repeatForever);
    repeats_->setEnabled(!s.repeatForever);
    pause_->setValue(s.pauseSeconds);
    recordKey_->setCurrentText(s.recordKey);
    playKey_->setCurrentText(s.playKey);
    refreshButtons();
}

void ControlPanel::refreshButtons() {
    const Settings& s = session_.settings();
    const bool recording = session_.recording();
    const bool playing = session_.playing();
    record_->setText((recording ? tr("Stop recording (%1)") : tr("Record (%1)")).arg(s.recordKey));
    play_->setText((playing ? tr("Stop macro (%1)") : tr("Run macro (%1)")).arg(s.playKey));
    record_->setEnabled(!playing);
    play_->setEnabled(!recording);
}

} // namespace easytask
