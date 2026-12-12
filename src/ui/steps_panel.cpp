#include "ui/steps_panel.h"

#include "ui/theme.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QVBoxLayout>

namespace easytask {

StepsPanel::StepsPanel(MacroSession& session, QWidget* parent)
    : QGroupBox(tr("Macro steps"), parent), session_(session), list_(new QListWidget),
      pages_(new QStackedWidget) {
    auto* layout = new QVBoxLayout(this);
    layout->addWidget(hintLabel(tr("Steps run from top to bottom. Double-click one to edit it.")));
    auto* empty = hintLabel(tr("No steps yet.\n\nRecord your actions with step 2, or add them "
                               "one by one with the buttons below."));
    empty->setAlignment(Qt::AlignCenter);
    list_->setAlternatingRowColors(true);
    pages_->setMinimumWidth(440);
    pages_->addWidget(empty);
    pages_->addWidget(list_);
    layout->addWidget(pages_, 1);
    layout->addLayout(buildAddRow());
    layout->addLayout(buildManageRow());
    connect(list_, &QListWidget::itemDoubleClicked, this, [this] { edit(); });
    connect(list_, &QListWidget::currentRowChanged, this, [this] { updateButtons(); });
    connect(&session_, &MacroSession::stateChanged, this, [this] { updateButtons(); });
    connect(&session_, &MacroSession::stepsChanged, this, &StepsPanel::refresh);
    connect(&session_, &MacroSession::stepStarted, list_,
            [this](int row) { list_->setCurrentRow(row); });
    updateButtons();
}

QPushButton* StepsPanel::makeButton(const QString& name, const QString& text, QHBoxLayout* row) {
    auto* button = new QPushButton(text);
    button->setObjectName(name);
    row->addWidget(button);
    return button;
}

QHBoxLayout* StepsPanel::buildAddRow() {
    auto* row = new QHBoxLayout;
    row->addWidget(new QLabel(tr("Add step:")));
    const auto button = [&](const QString& name, const QString& text, const Step& step) {
        auto* widget = makeButton(name, text, row);
        connect(widget, &QPushButton::clicked, this, [this, step] { add(step); });
        addButtons_.push_back(widget);
    };
    button("Add click", tr("Click"), ClickStep{});
    button("Add auto click", tr("Auto click"), AutoClickStep{});
    button("Add wait", tr("Wait"), WaitStep{});
    button("Add key", tr("Key"), KeyStep{});
    row->addStretch();
    return row;
}

QHBoxLayout* StepsPanel::buildManageRow() {
    auto* row = new QHBoxLayout;
    edit_ = makeButton("Edit", tr("Edit"), row);
    delete_ = makeButton("Delete", tr("Delete"), row);
    up_ = makeButton("Move up", tr("Move up"), row);
    down_ = makeButton("Move down", tr("Move down"), row);
    row->addStretch();
    clear_ = makeButton("Clear all", tr("Clear all"), row);
    setRole(clear_, "danger");
    connect(edit_, &QPushButton::clicked, this, [this] { edit(); });
    connect(delete_, &QPushButton::clicked, this, [this] {
        if (const auto selected = selectedRow(); selected && !session_.busy()) {
            session_.removeStep(*selected);
        }
    });
    connect(up_, &QPushButton::clicked, this, [this] { move(-1); });
    connect(down_, &QPushButton::clicked, this, [this] { move(1); });
    connect(clear_, &QPushButton::clicked, this, [this] { clear(); });
    return row;
}

void StepsPanel::move(int offset) {
    if (const auto row = selectedRow(); row && !session_.busy()) {
        session_.moveStep(*row, offset);
    }
}

void StepsPanel::updateButtons() {
    const bool idle = !session_.recording() && !session_.playing();
    const auto row = selectedRow();
    const bool selected = idle && row.has_value();
    const bool editable = selected && !std::holds_alternative<RecordingStep>(
                                          session_.steps().at(static_cast<std::size_t>(*row)));
    for (QPushButton* button : addButtons_) {
        button->setEnabled(idle);
    }
    edit_->setEnabled(editable);
    delete_->setEnabled(selected);
    up_->setEnabled(selected && *row > 0);
    down_->setEnabled(selected && *row + 1 < list_->count());
    clear_->setEnabled(idle && list_->count() > 0);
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
    pages_->setCurrentIndex(list_->count() > 0 ? 1 : 0);
    updateButtons();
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
