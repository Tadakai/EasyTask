#pragma once

#include "ui/macro_session.h"

#include <QWidget>

class QCheckBox;
class QComboBox;
class QDoubleSpinBox;
class QPushButton;
class QSpinBox;
class QVBoxLayout;

namespace easytask {

/// Record, repeat options, hotkeys and macro files.
class ControlPanel : public QWidget {
    Q_OBJECT

public:
    ControlPanel(MacroSession& session, QWidget* parent = nullptr);

    /// Copies the session settings into the widgets.
    void showSettings();

private:
    void buildRecording(QVBoxLayout* layout);
    void buildPlayback(QVBoxLayout* layout);
    void buildHotkeys(QVBoxLayout* layout);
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
