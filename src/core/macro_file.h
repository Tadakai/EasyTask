#pragma once

#include "core/step.h"

#include <QSize>
#include <QStringList>

namespace easytask {

/// XKB codes of the offered keyboard layouts; the first one is the default.
inline const QStringList keyboardLayouts{"us", "gb", "br", "es", "latam", "fr", "de", "ru"};

struct Settings {
    QString program;
    QSize screenSize{1280, 720};
    QString layout = keyboardLayouts.first();
    int repeats = 10;
    bool repeatForever = false;
    double pauseSeconds = 1;
    QString recordKey = QStringLiteral("F9");
    QString playKey = QStringLiteral("F10");
    bool floatingClock = false;
};

struct Macro {
    Settings settings;
    std::vector<Step> steps;
};

struct LoadResult {
    std::optional<Macro> macro; ///< Empty when the file could not be used.
    QString error;              ///< Why it could not be used.
    int skippedSteps = 0;
};

LoadResult loadMacro(const QString& path);

/// Writes the file atomically. Returns the error message on failure.
std::optional<QString> saveMacro(const QString& path, const Macro& macro);

} // namespace easytask
