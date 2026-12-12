#include "system/desktop_entry.h"

#include <QFileInfo>
#include <QHash>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>

namespace easytask {
namespace {

/// Key/value pairs of the [Desktop Entry] group.
QHash<QString, QString> mainGroup(const QString& content) {
    QHash<QString, QString> values;
    bool inside = false;
    for (const QString& line : content.split('\n')) {
        const QString text = line.trimmed();
        if (text.startsWith('[')) {
            inside = text == "[Desktop Entry]";
            continue;
        }
        const qsizetype equals = text.indexOf('=');
        if (inside && equals > 0 && !text.startsWith('#')) {
            values.insert(text.left(equals).trimmed(), text.mid(equals + 1).trimmed());
        }
    }
    return values;
}

bool hidden(const QHash<QString, QString>& entry) {
    if (entry.value("Type", "Application") != "Application") {
        return true;
    }
    for (const auto* key : {"NoDisplay", "Hidden", "Terminal"}) {
        if (entry.value(QLatin1String(key)) == "true") {
            return true;
        }
    }
    const QString tryExec = entry.value("TryExec");
    return !tryExec.isEmpty() && QStandardPaths::findExecutable(tryExec).isEmpty();
}

/// Removes field codes such as %U and flatpak's "@@" markers.
QString cleanCommand(QString command) {
    static const QRegularExpression fieldCodes(R"(\s*(@@u?|@@|(?<!%)%[a-zA-Z]))");
    command.remove(fieldCodes);
    return command.replace("%%", "%");
}

QString localizedName(const QHash<QString, QString>& entry, const QString& language) {
    for (const QString& locale : {language, language.section('_', 0, 0)}) {
        const QString name = entry.value("Name[" + locale + "]");
        if (!name.isEmpty()) {
            return name;
        }
    }
    return entry.value("Name");
}

} // namespace

std::optional<Program> parseDesktopEntry(const QString& content, const QString& id,
                                         const QString& language) {
    const auto entry = mainGroup(content);
    Program program{localizedName(entry, language),
                    cleanCommand(entry.value("Exec")),
                    entry.value("Path"),
                    {id.toLower()}};
    if (hidden(entry) || program.name.isEmpty() || program.command.isEmpty()) {
        return std::nullopt;
    }
    const QString windowClass = entry.value("StartupWMClass").toLower();
    if (!windowClass.isEmpty() && !program.ids.contains(windowClass)) {
        program.ids << windowClass;
    }
    return program;
}

QString executableName(const QString& command) {
    static const QSet<QString> generic{"sh",      "bash",       "env",      "python",
                                       "python3", "java",       "wine",     "flatpak",
                                       "snap",    "gtk-launch", "xdg-open", "electron"};
    QStringList parts = QProcess::splitCommand(command);
    while (!parts.isEmpty() &&
           (QFileInfo(parts.first()).fileName() == "env" || parts.first().contains('='))) {
        parts.removeFirst();
    }
    // Steam games and browser web apps share one executable.
    const bool shared = std::any_of(parts.begin(), parts.end(), [](const QString& part) {
        return part.contains("://") || part.startsWith("--app");
    });
    if (parts.isEmpty() || shared) {
        return {};
    }
    const QString name = QFileInfo(parts.first()).fileName();
    return generic.contains(name) ? QString() : name;
}

} // namespace easytask
