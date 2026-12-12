#pragma once

#include <QProcessEnvironment>
#include <QStringList>

namespace easytask {

/// Lowercase name of the running compositor or desktop.
QString desktopName(const QProcessEnvironment& environment);

/// Everything that prevents the program from working; empty when ready.
QStringList missingRequirements();

/// Variables that keep a child program inside the isolated X display.
QProcessEnvironment isolatedEnvironment(const QString& display, QProcessEnvironment base);

} // namespace easytask
