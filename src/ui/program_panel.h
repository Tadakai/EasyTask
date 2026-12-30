#pragma once

#include "system/program_catalog.h"
#include "ui/macro_session.h"

#include <QComboBox>
#include <QWidget>

class QHBoxLayout;

namespace easytask {

/// A combo box that refreshes its entries right before showing them.
class LazyComboBox : public QComboBox {
    Q_OBJECT

public:
    using QComboBox::QComboBox;
    void showPopup() override;

signals:
    void aboutToShow();
};

/// Chooses the program, screen size and keyboard layout.
class ProgramPanel : public QWidget {
    Q_OBJECT

public:
    ProgramPanel(MacroSession& session, QWidget* parent = nullptr);

    /// Copies the session settings into the widgets.
    void showSettings();

private:
    QHBoxLayout* buildProgramRow();
    QHBoxLayout* buildScreenRow();
    void reload();
    void fillList();
    void open();
    void browse();
    void checkWindow();
    /// Closes a screen of another size after asking; false cancels the opening.
    bool restartIfResized(const QSize& size);
    Program chosen(const QString& text) const;

    MacroSession& session_;
    QList<Program> programs_;
    LazyComboBox* program_ = nullptr;
    QComboBox* size_ = nullptr;
    QComboBox* layout_ = nullptr;
};

} // namespace easytask
