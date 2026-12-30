#pragma once

#include "ui/macro_session.h"

#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QGridLayout;
class QPushButton;
class QSpinBox;

namespace easytask {

/// Record, repeat options, hotkeys and macro files.
class ControlPanel : public QWidget {
    Q_OBJECT

public:
    ControlPanel(MacroSession& session, QWidget* parent = nullptr);

    /// Copies the session settings into the widgets.
    void showSettings();

private:
    void buildOptions(QGridLayout* grid);
    void buildActions(QGridLayout* grid);
    void readOptions();
    void readHotkeys();
    void refreshButtons();

    MacroSession& session_;
    QPushButton* record_ = nullptr;
    QPushButton* play_ = nullptr;
    QSpinBox* repeats_ = nullptr;
    QCheckBox* forever_ = nullptr;
    QDoubleSpinBox* pause_ = nullptr;
    QComboBox* recordKey_ = nullptr;
    QComboBox* playKey_ = nullptr;
};

} // namespace easytask
