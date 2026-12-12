#pragma once

#include <QString>

class QApplication;
class QWidget;

namespace easytask {

/// Gives the whole application the dark look with a blue accent.
void applyDarkTheme(QApplication& application);

/// Sets the "role" property used by the style sheet and restyles the widget.
void setRole(QWidget* widget, const QString& role);

} // namespace easytask
