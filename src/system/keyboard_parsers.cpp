#include "system/keyboard_parsers.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>

namespace easytask {
namespace {

std::optional<KeyboardLayout> byName(const QString& name, const XkbNames& names) {
    const auto found = names.find(name);
    if (found == names.end()) {
        return std::nullopt;
    }
    return *found;
}

QString settingValue(const QString& text, const QString& key) {
    const QRegularExpression pattern("^" + key + "=(.*)$", QRegularExpression::MultilineOption);
    return pattern.match(text).captured(1).trimmed();
}

} // namespace

XkbNames parseXkbRules(const QString& evdevList) {
    XkbNames names;
    QString section;
    const QRegularExpression entry(R"(^\s*(\S+)\s+(.+?)\s*$)");
    for (const QString& line : evdevList.split('\n')) {
        if (line.startsWith('!')) {
            section = line.mid(1).trimmed();
            continue;
        }
        const auto match = entry.match(line);
        if (!match.hasMatch()) {
            continue;
        }
        const QString code = match.captured(1);
        const QString description = match.captured(2);
        const qsizetype colon = description.indexOf(':');
        if (section == "layout") {
            names.insert(description, {code, {}});
        } else if (section == "variant" && colon > 0) {
            names.insert(description.mid(colon + 1).trimmed(), {description.left(colon), code});
        }
    }
    return names;
}

std::optional<KeyboardLayout> pickLayout(const QString& layouts, const QString& variants,
                                         int index) {
    const QStringList all = layouts.split(',');
    if (index < 0 || index >= all.size() || all[index].trimmed().isEmpty()) {
        return std::nullopt;
    }
    return KeyboardLayout{all[index].trimmed(), variants.split(',').value(index).trimmed()};
}

std::optional<KeyboardLayout> parseHyprland(const QString& json, const XkbNames& names) {
    const auto keyboards = QJsonDocument::fromJson(json.toUtf8()).object()["keyboards"].toArray();
    if (keyboards.isEmpty()) {
        return std::nullopt;
    }
    QJsonObject keyboard = keyboards.first().toObject();
    for (const auto& value : keyboards) {
        if (value.toObject()["main"].toBool()) {
            keyboard = value.toObject();
            break;
        }
    }
    const QString layouts = keyboard["layout"].toString();
    int index = keyboard["active_layout_index"].toInt(-1);
    if (index < 0) { // older releases only report the description
        const auto active = byName(keyboard["active_keymap"].toString(), names);
        index = active ? static_cast<int>(
                             std::max<qsizetype>(0, layouts.split(',').indexOf(active->layout)))
                       : 0;
    }
    return pickLayout(layouts, keyboard["variant"].toString(), index);
}

std::optional<KeyboardLayout> parseSway(const QString& json, const XkbNames& names) {
    for (const auto& value : QJsonDocument::fromJson(json.toUtf8()).array()) {
        const QJsonObject input = value.toObject();
        const auto layouts = input["xkb_layout_names"].toArray();
        if (input["type"] == "keyboard" && !layouts.isEmpty()) {
            const int index = input["xkb_active_layout_index"].toInt();
            return byName(layouts.at(index).toString(), names);
        }
    }
    return std::nullopt;
}

std::optional<KeyboardLayout> parseNiri(const QString& json, const XkbNames& names) {
    const auto root = QJsonDocument::fromJson(json.toUtf8()).object();
    const auto layouts = root["names"].toArray();
    return byName(layouts.at(root["current_idx"].toInt()).toString(), names);
}

std::optional<KeyboardLayout> parseGnome(const QString& inputSources) {
    static const QRegularExpression source(R"(\('xkb', '([^'+]+)(?:\+([^']*))?'\))");
    const auto match = source.match(inputSources);
    if (!match.hasMatch()) {
        return std::nullopt;
    }
    return KeyboardLayout{match.captured(1), match.captured(2)};
}

std::optional<KeyboardLayout> parseKde(const QString& kxkbrc, int activeIndex) {
    return pickLayout(settingValue(kxkbrc, "LayoutList"), settingValue(kxkbrc, "VariantList"),
                      activeIndex);
}

std::optional<KeyboardLayout> parseLabeled(const QString& text, const QString& layoutLabel,
                                           const QString& variantLabel) {
    const auto valueOf = [&](const QString& label) {
        const QRegularExpression pattern(label + R"(:[ \t]*(\S*))");
        return pattern.match(text).captured(1);
    };
    return pickLayout(valueOf(layoutLabel), valueOf(variantLabel), 0);
}

} // namespace easytask
