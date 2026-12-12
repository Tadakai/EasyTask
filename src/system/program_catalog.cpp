#include "system/program_catalog.h"

#include "system/command.h"
#include "system/environment.h"

#include <QDir>
#include <QDirIterator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStandardPaths>

#include <algorithm>
#include <unistd.h>

namespace easytask {
namespace {

QStringList applicationFolders() {
    QStringList folders = QStandardPaths::standardLocations(QStandardPaths::ApplicationsLocation);
    folders << QDir::homePath() + "/.local/share/flatpak/exports/share/applications"
            << "/var/lib/flatpak/exports/share/applications"
            << "/var/lib/snapd/desktop/applications";
    folders.removeDuplicates();
    return folders;
}

QString readFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

void addDesktopEntries(QList<Program>& programs, QSet<QString>& names) {
    const QString language = QLocale::system().name();
    QSet<QString> seen;
    for (const QString& folder : applicationFolders()) {
        QDirIterator files(folder, {"*.desktop"}, QDir::Files, QDirIterator::Subdirectories);
        while (files.hasNext()) {
            const QString path = files.next();
            QString id = QDir(folder).relativeFilePath(path).replace('/', '-');
            id.chop(QStringLiteral(".desktop").size());
            if (seen.contains(id)) { // user entries override system ones
                continue;
            }
            seen.insert(id);
            if (auto program = parseDesktopEntry(readFile(path), id, language)) {
                if (names.contains(program->name)) {
                    program->name += " (" + id + ")";
                }
                names.insert(program->name);
                programs << *program;
            }
        }
    }
}

void addAppImages(QList<Program>& programs, QSet<QString>& names) {
    for (const auto* folder : {"Applications", "AppImages", "Downloads", ".local/bin"}) {
        const QDir directory(QDir::homePath() + "/" + QLatin1String(folder));
        for (const auto& file : directory.entryInfoList({"*.AppImage", "*.appimage"},
                                                        QDir::Files | QDir::Executable)) {
            const QString name = file.completeBaseName();
            if (!names.contains(name)) {
                names.insert(name);
                programs << Program{
                    name, '"' + file.absoluteFilePath() + '"', {}, {name.toLower()}};
            }
        }
    }
}

void collectSwayClasses(const QJsonObject& node, QSet<QString>& classes) {
    if (node.contains("pid")) {
        const QString id = node["app_id"].toString();
        classes.insert(id.isEmpty() ? node["window_properties"]["class"].toString() : id);
    }
    for (const auto* key : {"nodes", "floating_nodes"}) {
        for (const auto& child : node[QLatin1String(key)].toArray()) {
            collectSwayClasses(child.toObject(), classes);
        }
    }
}

QJsonDocument query(const QString& program, const QStringList& arguments) {
    return QJsonDocument::fromJson(runCommand(program, arguments).value_or(QString()).toUtf8());
}

/// Window classes, on the compositors that report them.
QSet<QString> windowClasses() {
    const QString desktop = desktopName(QProcessEnvironment::systemEnvironment());
    QSet<QString> classes;
    if (desktop == "hyprland") {
        for (const auto& window : query("hyprctl", {"clients", "-j"}).array()) {
            classes.insert(window.toObject()["class"].toString().toLower());
        }
    } else if (desktop == "niri") {
        for (const auto& window : query("niri", {"msg", "--json", "windows"}).array()) {
            classes.insert(window.toObject()["app_id"].toString().toLower());
        }
    } else if (desktop == "sway") {
        collectSwayClasses(query("swaymsg", {"-t", "get_tree", "-r"}).object(), classes);
    }
    classes.remove(QString());
    return classes;
}

/// Executable names of this user's processes; works on any desktop.
QSet<QString> processNames() {
    QSet<QString> names;
    for (const QString& entry : QDir("/proc").entryList(QDir::Dirs)) {
        const QFileInfo folder("/proc/" + entry);
        if (entry.toInt() == 0 || folder.ownerId() != ::getuid()) {
            continue;
        }
        const QString command = readFile(folder.filePath() + "/cmdline").section(QChar(0), 0, 0);
        if (!command.isEmpty()) {
            names.insert(QFileInfo(command).fileName());
        }
    }
    return names;
}

} // namespace

QList<Program> installedPrograms() {
    QList<Program> programs;
    QSet<QString> names;
    addDesktopEntries(programs, names);
    addAppImages(programs, names);
    std::sort(programs.begin(), programs.end(), [](const Program& a, const Program& b) {
        return a.name.compare(b.name, Qt::CaseInsensitive) < 0;
    });
    return programs;
}

QStringList runningPrograms(const QList<Program>& programs) {
    const QSet<QString> classes = windowClasses();
    const QSet<QString> processes = processNames();
    const QStringList flatpaks = runCommand("flatpak", {"ps", "--columns=application"})
                                     .value_or(QString())
                                     .split('\n', Qt::SkipEmptyParts);
    QStringList running;
    for (const Program& program : programs) {
        const QString executable = executableName(program.command);
        const bool byClass = std::any_of(program.ids.begin(), program.ids.end(),
                                         [&](const QString& id) { return classes.contains(id); });
        const QStringList words = program.command.split(' ');
        const bool byFlatpak = std::any_of(flatpaks.begin(), flatpaks.end(),
                                           [&](const QString& app) { return words.contains(app); });
        if (byClass || byFlatpak || (!executable.isEmpty() && processes.contains(executable))) {
            running << program.name;
        }
    }
    return running;
}

} // namespace easytask
