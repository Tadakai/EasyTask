#pragma once

#include "ui/macro_session.h"
#include "ui/step_editor.h"

#include <QGroupBox>

class QListWidget;

namespace easytask {

/// The ordered list of steps and the buttons that change it.
class StepsPanel : public QGroupBox {
    Q_OBJECT

public:
    StepsPanel(MacroSession& session, QWidget* parent = nullptr);

private:
    void refresh(int selectedRow);
    void add(const Step& step);
    void edit();
    void clear();
    void openEditor(const Step& step, const std::function<void(const Step&)>& save);
    std::optional<int> selectedRow() const;

    MacroSession& session_;
    QListWidget* list_ = nullptr;
    StepEditor* editor_ = nullptr; ///< Set while the editor is open.
};

} // namespace easytask
