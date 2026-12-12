#pragma once

#include "ui/clock_view.h"
#include "ui/macro_session.h"
#include "x11/window_title.h"

#include <QMainWindow>
#include <QShortcut>

#include <memory>

class QCheckBox;
class QLabel;

namespace easytask {

class ControlPanel;
class ProgramPanel;

/// Puts the panels together and keeps the clocks up to date.
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    MainWindow(const QString& configPath, const QString& screenTitle);
    ~MainWindow() override;

    MacroSession& session() { return session_; }

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    void buildLayout();
    QWidget* buildSidebar();
    void showSettings();
    void showHotkeys();
    void updateClocks();
    void showFloatingClock(bool visible);

    MacroSession session_;
    WindowTitle title_;
    ProgramPanel* program_ = nullptr;
    ControlPanel* control_ = nullptr;
    ClockView* clock_ = nullptr;
    QCheckBox* floating_ = nullptr;
    QLabel* status_ = nullptr;
    QShortcut* recordShortcut_ = nullptr;
    QShortcut* playShortcut_ = nullptr;
    std::unique_ptr<ClockView> floatingClock_;
};

} // namespace easytask
