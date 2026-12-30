#include "core/macro_file.h"

#include "core/step_json.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QSaveFile>

#include <algorithm>

namespace easytask {
namespace {

constexpr int formatVersion = 1;
const QString formatName = QStringLiteral("easytask-macro");

QJsonObject settingsToJson(const Settings& s) {
    return {{"program", s.program},
            {"width", s.screenSize.width()},
            {"height", s.screenSize.height()},
            {"layout", s.layout},
            {"repeats", s.repeats},
            {"forever", s.repeatForever},
            {"pauseSeconds", s.pauseSeconds},
            {"recordKey", s.recordKey},
            {"playKey", s.playKey},
            {"floatingClock", s.floatingClock}};
}

Settings settingsFromJson(const QJsonObject& o) {
    Settings s;
    s.program = o["program"].toString();
    s.screenSize = {std::clamp(o["width"].toInt(s.screenSize.width()), 100, 9999),
                    std::clamp(o["height"].toInt(s.screenSize.height()), 100, 9999)};
    const QString layout = o["layout"].toString();
    s.layout = keyboardLayouts.contains(layout) ? layout : s.layout;
    s.repeats = std::clamp(o["repeats"].toInt(s.repeats), 1, 1'000'000);
    s.repeatForever = o["forever"].toBool(s.repeatForever);
    s.pauseSeconds = std::clamp(o["pauseSeconds"].toDouble(s.pauseSeconds), 0.0, 100'000.0);
    s.recordKey = o["recordKey"].toString(s.recordKey);
    s.playKey = o["playKey"].toString(s.playKey);
    s.floatingClock = o["floatingClock"].toBool(s.floatingClock);
    return s;
}

LoadResult failure(const QString& message) {
    return {std::nullopt, message, 0};
}

} // namespace

LoadResult loadMacro(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return failure(file.errorString());
    }
    QJsonParseError parseError{};
    const auto document = QJsonDocument::fromJson(file.readAll(), &parseError);
    const QJsonObject root = document.object();
    if (parseError.error != QJsonParseError::NoError || root["format"] != formatName) {
        return failure(QStringLiteral("Not an EasyTask macro file"));
    }
    if (root["version"].toInt() != formatVersion) {
        return failure(QStringLiteral("Unsupported macro file version"));
    }
    Macro macro{settingsFromJson(root["settings"].toObject()), {}};
    int skipped = 0;
    for (const auto& value : root["steps"].toArray()) {
        if (auto step = stepFromJson(value.toObject())) {
            macro.steps.push_back(std::move(*step));
        } else {
            ++skipped;
        }
    }
    return {std::move(macro), {}, skipped};
}

std::optional<QString> saveMacro(const QString& path, const Macro& macro) {
    QJsonArray steps;
    for (const auto& step : macro.steps) {
        steps.append(stepToJson(step));
    }
    const QJsonObject root{{"format", formatName},
                           {"version", formatVersion},
                           {"settings", settingsToJson(macro.settings)},
                           {"steps", steps}};
    QDir().mkpath(QFileInfo(path).absolutePath());
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly) ||
        file.write(QJsonDocument(root).toJson(QJsonDocument::Compact)) < 0 || !file.commit()) {
        return file.errorString();
    }
    return std::nullopt;
}

} // namespace easytask
