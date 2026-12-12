#pragma once

#include "core/step.h"
#include "x11/isolated_screen.h"

#include <QDialog>
#include <QLineEdit>

class QFormLayout;
class QLabel;
class QSpinBox;

namespace easytask {

/// A line edit that records the name of the key pressed in it.
class KeyEdit : public QLineEdit {
    Q_OBJECT

public:
    using QLineEdit::QLineEdit;

protected:
    void keyPressEvent(QKeyEvent* event) override;
};

/// Non-modal dialog that creates or changes one step (never a recording).
class StepEditor : public QDialog {
    Q_OBJECT

public:
    StepEditor(const Step& step, IsolatedScreen& screen, QWidget* parent);
    ~StepEditor() override;

    Step step() const { return read_(); }

    void accept() override;

private:
    void build(const ClickStep& step);
    void build(const AutoClickStep& step);
    void build(const WaitStep& step);
    void build(const KeyStep& step);
    void addPointFields(int x, int y);
    void startPick();
    void pollPick();

    IsolatedScreen& screen_;
    QFormLayout* form_ = nullptr;
    QLabel* notice_ = nullptr;
    QSpinBox* x_ = nullptr;
    QSpinBox* y_ = nullptr;
    QTimer* pickTimer_ = nullptr;
    std::function<Step()> read_;
};

} // namespace easytask
