#pragma once

#include <QString>
#include <QStringList>

#include <optional>

namespace easytask {

struct Program {
    QString name;
    QString command;
    QString workingDirectory;
    QStringList ids; ///< Lowercase window classes that identify the program.
};

/// Parses a .desktop file. Returns nothing for entries that should not be listed.
std::optional<Program> parseDesktopEntry(const QString& content, const QString& id,
                                         const QString& language);

/// Executable name of a command, or empty when too generic to identify a program.
QString executableName(const QString& command);

} // namespace easytask
