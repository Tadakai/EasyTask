#include "ui/steps_panel.h"

#include <QGridLayout>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>

namespace easytask {

StepsPanel::StepsPanel(MacroSession& session, QWidget* parent)
    : QGroupBox(tr("Macro steps (run from top to bottom)"), parent), session_(session),
      list_(new QListWidget) {
    auto* layout = new QGridLayout(this);
    list_->setMinimumWidth(440);
    layout->addWidget(list_, 0, 0, 1, 4);
    const auto button = [&](const QString& text, int row, int column, auto action) {
        auto* widget = new QPushButton(text);
        widget->setObjectName(text);
        connect(widget, &QPushButton::clicked, this, action);
        layout->addWidget(widget, row, column);
    };
    button(tr("Add click"), 1, 0, [this] { add(ClickStep{}); });
    button(tr("Add auto click"), 1, 1, [this] { add(AutoClickStep{}); });
    button(tr("Add wait"), 1, 2, [this] { add(WaitStep{}); });
    button(tr("Add key"), 1, 3, [this] { add(KeyStep{}); });
    button(tr("Edit"), 2, 0, [this] { edit(); });
    button(tr("Delete"), 2, 1, [this] {
        if (const auto row = selectedRow(); row && !session_.busy()) {
            session_.removeStep(*row);
        }
    });
    const auto move = [this](int offset) {
        if (const auto row = selectedRow(); row && !session_.busy()) {
            session_.moveStep(*row, offset);
        }
    };
    button(tr("Move up"), 2, 2, [move] { move(-1); });
    button(tr("Move down"), 2, 3, [move] { move(1); });
    button(tr("Clear all"), 3, 0, [this] { clear(); });
    connect(list_, &QListWidget::itemDoubleClicked, this, [this] { edit(); });
    connect(&session_, &MacroSession::stepsChanged, this, &StepsPanel::refresh);
    connect(&session_, &MacroSession::stepStarted, list_,
            [this](int row) { list_->setCurrentRow(row); });
}

std::optional<int> StepsPanel::selectedRow() const {
    const int row = list_->currentRow();
    return row < 0 ? std::nullopt : std::optional<int>(row);
}

void StepsPanel::refresh(int selectedRow) {
    list_->clear();
    int number = 1;
    for (const Step& step : session_.steps()) {
        list_->addItem(QStringLiteral("%1. %2").arg(number++).arg(describe(step)));
    }
    list_->setCurrentRow(selectedRow);
}

void StepsPanel::openEditor(const Step& step, const std::function<void(const Step&)>& save) {
    session_.setEditing(true);
    editor_ = new StepEditor(step, session_.screen(), this);
    editor_->setAttribute(Qt::WA_DeleteOnClose);
    connect(editor_, &QDialog::finished, this, [this, save](int result) {
        session_.setEditing(false);
        if (result == QDialog::Accepted) {
            save(editor_->step());
        }
        editor_ = nullptr;
    });
    editor_->show();
}

void StepsPanel::add(const Step& step) {
    if (editor_) {
        editor_->raise();
    } else if (!session_.busy()) {
        const auto after = selectedRow();
        openEditor(step, [this, after](const Step& saved) { session_.insertStep(saved, after); });
    }
}

void StepsPanel::edit() {
    const auto row = selectedRow();
    if (!row || session_.busy()) {
        return;
    }
    const Step step = session_.steps().at(static_cast<std::size_t>(*row));
    if (std::holds_alternative<RecordingStep>(step)) {
        QMessageBox::information(this, tr("Edit"),
                                 tr("Recordings cannot be edited: delete and record again."));
        return;
    }
    openEditor(step, [this, row](const Step& saved) { session_.replaceStep(*row, saved); });
}

void StepsPanel::clear() {
    if (!session_.steps().empty() && !session_.busy() &&
        QMessageBox::question(this, tr("Clear"), tr("Delete every step?")) == QMessageBox::Yes) {
        session_.clearSteps();
    }
}

} // namespace easytask
