#pragma once

#include <QStringList>

#include <optional>

namespace easytask {

/// Output of a short command, or nothing if it is missing, fails or times out.
std::optional<QString> runCommand(const QString& program, const QStringList& arguments);

} // namespace easytask
