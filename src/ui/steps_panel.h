#pragma once

#include "ui/macro_session.h"
#include "ui/step_editor.h"

#include <QWidget>

class QHBoxLayout;
class QListWidget;
class QPushButton;

namespace easytask {

/// The ordered list of steps and the buttons that change it.
class StepsPanel : public QWidget {
    Q_OBJECT

public:
    StepsPanel(MacroSession& session, QWidget* parent = nullptr);

private:
    QPushButton* makeButton(const QString& name, const QString& text, QHBoxLayout* row);
    QHBoxLayout* buildAddRow();
    QHBoxLayout* buildManageRow();
    void updateButtons();
    void move(int offset);
    void refresh(int selectedRow);
    void add(const Step& step);
    void edit();
    void clear();
    void openEditor(const Step& step, const std::function<void(const Step&)>& save);
    std::optional<int> selectedRow() const;

    MacroSession& session_;
    QListWidget* list_ = nullptr;
    std::vector<QPushButton*> addButtons_;
    QPushButton* edit_ = nullptr;
    QPushButton* delete_ = nullptr;
    QPushButton* up_ = nullptr;
    QPushButton* down_ = nullptr;
    QPushButton* clear_ = nullptr;
    StepEditor* editor_ = nullptr; ///< Set while the editor is open.
};

} // namespace easytask
