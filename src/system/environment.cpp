#include "system/environment.h"

#include <QStandardPaths>

namespace easytask {

QString desktopName(const QProcessEnvironment& environment) {
    if (environment.contains("HYPRLAND_INSTANCE_SIGNATURE")) {
        return QStringLiteral("hyprland");
    }
    if (environment.contains("SWAYSOCK")) {
        return QStringLiteral("sway");
    }
    if (environment.contains("NIRI_SOCKET")) {
        return QStringLiteral("niri");
    }
    const QString desktop = environment.value("XDG_CURRENT_DESKTOP").toLower();
    for (const auto* known : {"gnome", "kde"}) {
        if (desktop.contains(QLatin1String(known))) {
            return QLatin1String(known);
        }
    }
    return desktop.isEmpty() ? QStringLiteral("unknown") : desktop;
}

QStringList missingRequirements() {
    QStringList missing;
    if (QStandardPaths::findExecutable("Xephyr").isEmpty()) {
        missing << QStringLiteral("the Xephyr program");
    }
    if (qEnvironmentVariableIsEmpty("DISPLAY")) {
        missing << QStringLiteral("XWayland (DISPLAY is empty; on niri use xwayland-satellite)");
    }
    return missing;
}

QProcessEnvironment isolatedEnvironment(const QString& display, QProcessEnvironment base) {
    for (const auto* name :
         {"WAYLAND_SOCKET", "HYPRLAND_INSTANCE_SIGNATURE", "SWAYSOCK", "I3SOCK", "NIRI_SOCKET"}) {
        base.remove(QLatin1String(name));
    }
    // Without this value many programs fall back to "wayland-0" and escape the screen.
    base.insert("WAYLAND_DISPLAY", "easytask-no-wayland");
    base.insert("DISPLAY", display);
    base.insert("XDG_SESSION_TYPE", "x11");
    base.insert("GDK_BACKEND", "x11");
    base.insert("QT_QPA_PLATFORM", "xcb");
    base.insert("SDL_VIDEODRIVER", "x11");
    base.insert("CLUTTER_BACKEND", "x11");
    base.insert("MOZ_ENABLE_WAYLAND", "0");
    base.insert("ELECTRON_OZONE_PLATFORM_HINT", "x11");
    return base;
}

} // namespace easytask
