#include "system/keyboard_detect.h"

#include "system/command.h"
#include "system/environment.h"

#include <QDir>
#include <QFile>
#include <QRegularExpression>

namespace easytask {
namespace {

using Found = std::optional<KeyboardLayout>;

QString readFile(const QString& path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

XkbNames systemXkbNames() {
    const QString root = qEnvironmentVariable("XKB_CONFIG_ROOT", "/usr/share/X11/xkb");
    return parseXkbRules(readFile(root + "/rules/evdev.lst"));
}

QString output(const QString& program, const QStringList& arguments) {
    return runCommand(program, arguments).value_or(QString());
}

Found fromGnome() {
    const QString schema = QStringLiteral("org.gnome.desktop.input-sources");
    // "mru-sources" starts with the layout in use; "sources" is only the list.
    const Found recent = parseGnome(output("gsettings", {"get", schema, "mru-sources"}));
    return recent ? recent : parseGnome(output("gsettings", {"get", schema, "sources"}));
}

Found fromKde() {
    const QString config = qEnvironmentVariable("XDG_CONFIG_HOME", QDir::homePath() + "/.config");
    const QStringList service{"org.kde.keyboard", "/Layouts"};
    const QString method = QStringLiteral("org.kde.KeyboardLayouts.getLayout");
    auto reply = runCommand("qdbus6", service + QStringList{method});
    if (!reply) {
        reply = runCommand("qdbus", service + QStringList{method});
    }
    const int index = reply ? reply->trimmed().toInt() : 0;
    return parseKde(readFile(config + "/kxkbrc"), index);
}

Found fromCompositor(const QString& desktop) {
    if (desktop == "hyprland") {
        return parseHyprland(output("hyprctl", {"devices", "-j"}), systemXkbNames());
    }
    if (desktop == "sway") {
        return parseSway(output("swaymsg", {"-t", "get_inputs", "-r"}), systemXkbNames());
    }
    if (desktop == "niri") {
        return parseNiri(output("niri", {"msg", "--json", "keyboard-layouts"}), systemXkbNames());
    }
    if (desktop == "gnome") {
        return fromGnome();
    }
    return desktop == "kde" ? fromKde() : std::nullopt;
}

} // namespace

DetectedLayout detectKeyboardLayout() {
    const QString desktop = desktopName(QProcessEnvironment::systemEnvironment());
    if (const Found found = fromCompositor(desktop)) {
        return {*found, desktop};
    }
    if (const Found found = pickLayout(qEnvironmentVariable("XKB_DEFAULT_LAYOUT"),
                                       qEnvironmentVariable("XKB_DEFAULT_VARIANT"), 0)) {
        return {*found, "XKB_DEFAULT_LAYOUT"};
    }
    if (const Found found =
            parseLabeled(output("localectl", {"status"}), "X11 Layout", "X11 Variant")) {
        return {*found, "localectl"};
    }
    if (const Found found = parseLabeled(output("setxkbmap", {"-query"}), "layout", "variant")) {
        return {*found, "setxkbmap"};
    }
    return {{"us", {}}, "default"};
}

} // namespace easytask
