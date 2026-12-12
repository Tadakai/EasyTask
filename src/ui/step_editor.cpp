#include "ui/step_editor.h"

#include "ui/theme.h"

#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QPushButton>
#include <QSpinBox>
#include <QTimer>
#include <QVBoxLayout>

namespace easytask {
namespace {

QSpinBox* spinBox(int minimum, int value) {
    auto* box = new QSpinBox;
    box->setRange(minimum, 1000000);
    box->setValue(value);
    return box;
}

QDoubleSpinBox* decimalBox(double value) {
    auto* box = new QDoubleSpinBox;
    box->setRange(0, 1000000);
    box->setDecimals(2);
    box->setValue(value);
    return box;
}

QComboBox* buttonBox(MouseButton button) {
    auto* box = new QComboBox;
    box->addItems({"Left", "Middle", "Right"});
    box->setCurrentIndex(static_cast<int>(button) - 1);
    return box;
}

MouseButton buttonOf(const QComboBox* box) {
    return static_cast<MouseButton>(box->currentIndex() + 1);
}

} // namespace

void KeyEdit::keyPressEvent(QKeyEvent* event) {
    const QString name = keysymName(event->nativeVirtualKey());
    if (!name.isEmpty()) {
        setText(name);
    }
}

StepEditor::StepEditor(const Step& step, IsolatedScreen& screen, QWidget* parent)
    : QDialog(parent), screen_(screen), form_(new QFormLayout), notice_(new QLabel),
      pickTimer_(new QTimer(this)) {
    setWindowTitle(tr("Step"));
    std::visit(
        [this](const auto& value) {
            if constexpr (!std::is_same_v<std::decay_t<decltype(value)>, RecordingStep>) {
                build(value);
            }
        },
        step);
    notice_->setWordWrap(true);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel);
    setRole(buttons->button(QDialogButtonBox::Save), "primary");
    connect(buttons, &QDialogButtonBox::accepted, this, &StepEditor::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &StepEditor::reject);
    auto* layout = new QVBoxLayout(this);
    layout->addLayout(form_);
    layout->addWidget(notice_);
    layout->addWidget(buttons);
    connect(pickTimer_, &QTimer::timeout, this, &StepEditor::pollPick);
}

StepEditor::~StepEditor() {
    if (pickTimer_->isActive()) {
        screen_.cancelPointPick();
    }
}

void StepEditor::addPointFields(int x, int y) {
    x_ = spinBox(0, x);
    y_ = spinBox(0, y);
    form_->addRow(tr("Position X"), x_);
    form_->addRow(tr("Position Y"), y_);
    auto* pick = new QPushButton(tr("Pick on the isolated screen"));
    pick->setObjectName("pick");
    connect(pick, &QPushButton::clicked, this, &StepEditor::startPick);
    form_->addRow(pick);
}

void StepEditor::build(const ClickStep& step) {
    auto* button = buttonBox(step.button);
    auto* times = spinBox(1, step.times);
    form_->addRow(tr("Mouse button"), button);
    addPointFields(step.x, step.y);
    form_->addRow(tr("Times"), times);
    read_ = [=, this] {
        return ClickStep{buttonOf(button), x_->value(), y_->value(), times->value()};
    };
}

void StepEditor::build(const AutoClickStep& step) {
    auto* button = buttonBox(step.button);
    form_->addRow(tr("Mouse button"), button);
    addPointFields(step.x, step.y);
    auto* interval = spinBox(minimumIntervalMs, step.intervalMs);
    auto* mode = new QComboBox;
    mode->addItems({"Clicks", "Seconds", "Until stopped"});
    mode->setCurrentIndex(static_cast<int>(step.mode));
    auto* amount = decimalBox(step.amount);
    form_->addRow(tr("Interval (ms)"), interval);
    form_->addRow(tr("Duration in"), mode);
    form_->addRow(tr("Amount"), amount);
    read_ = [=, this] {
        return AutoClickStep{buttonOf(button),
                             x_->value(),
                             y_->value(),
                             interval->value(),
                             static_cast<RepeatMode>(mode->currentIndex()),
                             amount->value()};
    };
}

void StepEditor::build(const WaitStep& step) {
    auto* seconds = decimalBox(step.seconds);
    form_->addRow(tr("Seconds"), seconds);
    read_ = [=] { return WaitStep{seconds->value()}; };
}

void StepEditor::build(const KeyStep& step) {
    auto* key = new KeyEdit(step.key);
    auto* times = spinBox(1, step.times);
    form_->addRow(tr("Key (press it here)"), key);
    form_->addRow(tr("Times"), times);
    read_ = [=] { return KeyStep{key->text(), times->value()}; };
}

void StepEditor::accept() {
    if (const auto problem = validate(step())) {
        notice_->setText(*problem);
        return;
    }
    QDialog::accept();
}

void StepEditor::startPick() {
    if (!screen_.isOpen()) {
        notice_->setText(tr("Open a program first."));
    } else if (!screen_.beginPointPick()) {
        notice_->setText(tr("Could not grab the pointer. Close open menus and try again."));
    } else {
        notice_->setText(tr("Now click the point on the isolated screen."));
        pickTimer_->start(30);
    }
}

void StepEditor::pollPick() {
    if (!screen_.isOpen()) {
        pickTimer_->stop();
        return;
    }
    if (const auto point = screen_.pollPointPick()) {
        pickTimer_->stop();
        x_->setValue(point->x());
        y_->setValue(point->y());
        notice_->setText(tr("Picked %1, %2").arg(point->x()).arg(point->y()));
        raise();
    }
}

} // namespace easytask
