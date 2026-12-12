#pragma once

#include <QHash>
#include <QString>

#include <optional>

namespace easytask {

struct KeyboardLayout {
    QString layout;
    QString variant;
};

/// Maps a layout description such as "Portuguese (Brazil)" to its XKB codes.
using XkbNames = QHash<QString, KeyboardLayout>;

XkbNames parseXkbRules(const QString& evdevList);
std::optional<KeyboardLayout> parseHyprland(const QString& json, const XkbNames& names);
std::optional<KeyboardLayout> parseSway(const QString& json, const XkbNames& names);
std::optional<KeyboardLayout> parseNiri(const QString& json, const XkbNames& names);
std::optional<KeyboardLayout> parseGnome(const QString& inputSources);
std::optional<KeyboardLayout> parseKde(const QString& kxkbrc, int activeIndex);

/// Reads "<layoutLabel>: value" lines from localectl or setxkbmap output.
std::optional<KeyboardLayout> parseLabeled(const QString& text, const QString& layoutLabel,
                                           const QString& variantLabel);

/// Picks one entry from comma separated layout and variant lists.
std::optional<KeyboardLayout> pickLayout(const QString& layouts, const QString& variants,
                                         int index);

} // namespace easytask
