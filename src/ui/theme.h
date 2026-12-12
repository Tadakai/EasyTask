#pragma once

#include <QString>

class QApplication;
class QLabel;
class QWidget;

namespace easytask {

/// Gives the whole application the dark look with a blue accent.
void applyDarkTheme(QApplication& application);

/// Sets the "role" property used by the style sheet and restyles the widget.
void setRole(QWidget* widget, const QString& role);

/// A wrapped, muted label that explains a section.
QLabel* hintLabel(const QString& text);

} // namespace easytask
