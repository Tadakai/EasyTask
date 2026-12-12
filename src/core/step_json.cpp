#include "core/step_json.h"

#include <QJsonArray>

namespace easytask {
namespace {

QJsonObject toJson(const RecordingStep& step) {
    QJsonArray events;
    for (const auto& e : step.events) {
        events.append(QJsonArray{e.time, static_cast<int>(e.type), e.detail, e.x, e.y});
    }
    return {{"type", "recording"}, {"duration", step.duration}, {"events", events}};
}

QJsonObject toJson(const ClickStep& step) {
    return {{"type", "click"},
            {"button", static_cast<int>(step.button)},
            {"x", step.x},
            {"y", step.y},
            {"times", step.times}};
}

QJsonObject toJson(const AutoClickStep& step) {
    return {{"type", "autoClick"},
            {"button", static_cast<int>(step.button)},
            {"x", step.x},
            {"y", step.y},
            {"intervalMs", step.intervalMs},
            {"mode", static_cast<int>(step.mode)},
            {"amount", step.amount}};
}

QJsonObject toJson(const WaitStep& step) {
    return {{"type", "wait"}, {"seconds", step.seconds}};
}

QJsonObject toJson(const KeyStep& step) {
    return {{"type", "key"}, {"key", step.key}, {"times", step.times}};
}

bool validButton(int button) {
    return button >= 1 && button <= 3;
}

std::optional<InputEvent> eventFromJson(const QJsonValue& value) {
    const QJsonArray fields = value.toArray();
    if (fields.size() != 5) {
        return std::nullopt;
    }
    const int type = fields[1].toInt(-1);
    if (type < 0 || type > static_cast<int>(EventType::Motion)) {
        return std::nullopt;
    }
    // X11 key codes and button numbers fit in one byte.
    const int detail = fields[2].toInt(-1);
    if (detail < 0 || detail > 255) {
        return std::nullopt;
    }
    return InputEvent{fields[0].toDouble(), static_cast<EventType>(type), detail, fields[3].toInt(),
                      fields[4].toInt()};
}

std::optional<Step> recordingFromJson(const QJsonObject& object) {
    RecordingStep step;
    for (const auto& value : object["events"].toArray()) {
        const auto event = eventFromJson(value);
        const double previous = step.events.empty() ? 0 : step.events.back().time;
        if (!event || event->time < previous) {
            return std::nullopt;
        }
        step.events.push_back(*event);
    }
    const double end = step.events.empty() ? 0 : step.events.back().time;
    step.duration = std::max(end, object["duration"].toDouble(end));
    return step;
}

std::optional<Step> clickFromJson(const QJsonObject& object) {
    const int button = object["button"].toInt();
    if (!validButton(button)) {
        return std::nullopt;
    }
    return ClickStep{static_cast<MouseButton>(button), object["x"].toInt(-1), object["y"].toInt(-1),
                     object["times"].toInt()};
}

std::optional<Step> autoClickFromJson(const QJsonObject& object) {
    const int button = object["button"].toInt();
    const int mode = object["mode"].toInt(-1);
    if (!validButton(button) || mode < 0 || mode > static_cast<int>(RepeatMode::UntilStopped)) {
        return std::nullopt;
    }
    return AutoClickStep{static_cast<MouseButton>(button),
                         object["x"].toInt(-1),
                         object["y"].toInt(-1),
                         object["intervalMs"].toInt(),
                         static_cast<RepeatMode>(mode),
                         object["amount"].toDouble(-1)};
}

std::optional<Step> parse(const QJsonObject& object) {
    const QString type = object["type"].toString();
    if (type == "recording") {
        return recordingFromJson(object);
    }
    if (type == "click") {
        return clickFromJson(object);
    }
    if (type == "autoClick") {
        return autoClickFromJson(object);
    }
    if (type == "wait") {
        return WaitStep{object["seconds"].toDouble(-1)};
    }
    if (type == "key") {
        return KeyStep{object["key"].toString(), object["times"].toInt()};
    }
    return std::nullopt;
}

} // namespace

QJsonObject stepToJson(const Step& step) {
    return std::visit([](const auto& value) { return toJson(value); }, step);
}

std::optional<Step> stepFromJson(const QJsonObject& object) {
    auto step = parse(object);
    if (step && validate(*step)) {
        return std::nullopt;
    }
    return step;
}

} // namespace easytask
