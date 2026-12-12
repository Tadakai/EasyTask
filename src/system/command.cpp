#include "system/command.h"

#include <QProcess>

namespace easytask {

std::optional<QString> runCommand(const QString& program, const QStringList& arguments) {
    constexpr int timeoutMs = 2000;
    QProcess process;
    process.start(program, arguments, QIODevice::ReadOnly);
    if (!process.waitForFinished(timeoutMs) || process.exitStatus() != QProcess::NormalExit ||
        process.exitCode() != 0) {
        return std::nullopt;
    }
    return QString::fromUtf8(process.readAllStandardOutput());
}

} // namespace easytask
