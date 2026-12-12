#pragma once

#include "system/desktop_entry.h"

#include <QList>

namespace easytask {

/// Installed applications and AppImages, sorted by name.
QList<Program> installedPrograms();

/// Names of the listed programs that appear to be running.
QStringList runningPrograms(const QList<Program>& programs);

} // namespace easytask
