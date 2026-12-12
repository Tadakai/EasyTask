#include "core/step.h"

#include <algorithm>
#include <cmath>

namespace easytask {
namespace {

constexpr double settleSeconds = 0.03; // lets the target notice the pointer
constexpr double maximumValue = 1e9;

template <class... Ts> struct Overloaded : Ts... {
    using Ts::operator()...;
};
template <class... Ts> Overloaded(Ts...) -> Overloaded<Ts...>;

QString buttonName(MouseButton button) {
    switch (button) {
    case MouseButton::Left:
        return QStringLiteral("left");
    case MouseButton::Middle:
        return QStringLiteral("middle");
    case MouseButton::Right:
        return QStringLiteral("right");
    }
    return QStringLiteral("unknown");
}

QString describeAutoClick(const AutoClickStep& step) {
    QString end = QStringLiteral("until stopped");
    if (step.mode != RepeatMode::UntilStopped) {
        const auto unit = step.mode == RepeatMode::Clicks ? "clicks" : "seconds";
        end = QStringLiteral("for %1 %2").arg(step.amount).arg(QLatin1String(unit));
    }
    return QStringLiteral("Auto click %1 button at (%2, %3), every %4 ms, %5")
        .arg(buttonName(step.button))
        .arg(step.x)
        .arg(step.y)
        .arg(step.intervalMs)
        .arg(end);
}

bool inRange(double value, double minimum) {
    return std::isfinite(value) && value >= minimum && value < maximumValue;
}

std::optional<QString> problemIf(bool invalid, const char* message) {
    if (invalid) {
        return QString::fromLatin1(message);
    }
    return std::nullopt;
}

std::optional<long long> clickLimit(const AutoClickStep& step) {
    switch (step.mode) {
    case RepeatMode::Clicks:
        return static_cast<long long>(step.amount);
    case RepeatMode::Seconds:
        return std::max(1LL, std::llround(step.amount * 1000 / step.intervalMs));
    case RepeatMode::UntilStopped:
        break;
    }
    return std::nullopt;
}

struct ClickPlan {
    MouseButton button;
    QPoint position;
    double interval;
    std::optional<long long> count;
};

bool expandClicks(const ClickPlan& plan, const ActionConsumer& consume) {
    const int button = static_cast<int>(plan.button);
    const double hold = std::min(0.02, plan.interval / 2);
    if (!consume({0, EventType::Motion, 0, plan.position})) {
        return false;
    }
    double delay = settleSeconds;
    for (long long done = 0; !plan.count || done < *plan.count; ++done) {
        if (!consume({delay, EventType::ButtonPress, button, plan.position}) ||
            !consume({hold, EventType::ButtonRelease, button, plan.position})) {
            return false;
        }
        delay = plan.interval - hold;
    }
    return consume({delay, std::nullopt, 0, std::nullopt});
}

bool expandRecording(const RecordingStep& step, const ActionConsumer& consume) {
    double previous = 0;
    for (const auto& event : step.events) {
        const Action action{event.time - previous, event.type, event.detail,
                            QPoint(event.x, event.y)};
        if (!consume(action)) {
            return false;
        }
        previous = event.time;
    }
    return consume({std::max(0.0, step.duration - previous), std::nullopt, 0, std::nullopt});
}

bool expandKey(const KeyStep& step, const KeyResolver& keyCode, const ActionConsumer& consume) {
    const int code = keyCode(step.key);
    for (int i = 0; i < step.times; ++i) {
        if (!consume({0.05, EventType::KeyPress, code, std::nullopt}) ||
            !consume({0.03, EventType::KeyRelease, code, std::nullopt})) {
            return false;
        }
    }
    return true;
}

} // namespace

QString describe(const Step& step) {
    return std::visit(
        Overloaded{
            [](const RecordingStep& s) {
                return QStringLiteral("Recording: %1 events (%2 s)")
                    .arg(s.events.size())
                    .arg(s.duration, 0, 'f', 1);
            },
            [](const ClickStep& s) {
                return QStringLiteral("Click %1 button at (%2, %3), %4x")
                    .arg(buttonName(s.button))
                    .arg(s.x)
                    .arg(s.y)
                    .arg(s.times);
            },
            [](const AutoClickStep& s) { return describeAutoClick(s); },
            [](const WaitStep& s) { return QStringLiteral("Wait %1 s").arg(s.seconds); },
            [](const KeyStep& s) { return QStringLiteral("Key %1, %2x").arg(s.key).arg(s.times); },
        },
        step);
}

std::optional<QString> validate(const Step& step) {
    return std::visit(
        Overloaded{
            [](const RecordingStep& s) {
                return problemIf(!inRange(s.duration, 0), "Invalid recording duration");
            },
            [](const ClickStep& s) {
                return problemIf(s.x < 0 || s.y < 0 || s.times < 1, "Invalid click values");
            },
            [](const AutoClickStep& s) {
                const double minimum = s.mode == RepeatMode::Clicks ? 1 : 0;
                return problemIf(s.x < 0 || s.y < 0 || s.intervalMs < minimumIntervalMs ||
                                     !inRange(s.amount, minimum),
                                 "Invalid auto click values (minimum interval is 10 ms)");
            },
            [](const WaitStep& s) {
                return problemIf(!inRange(s.seconds, 0), "Invalid waiting time");
            },
            [](const KeyStep& s) {
                return problemIf(s.key.isEmpty() || s.times < 1, "Invalid key step");
            },
        },
        step);
}

bool forEachAction(const Step& step, const KeyResolver& keyCode, const ActionConsumer& consume) {
    return std::visit(
        Overloaded{
            [&](const RecordingStep& s) { return expandRecording(s, consume); },
            [&](const ClickStep& s) {
                return expandClicks({s.button, {s.x, s.y}, 0.1, s.times}, consume);
            },
            [&](const AutoClickStep& s) {
                return expandClicks({s.button, {s.x, s.y}, s.intervalMs / 1000.0, clickLimit(s)},
                                    consume);
            },
            [&](const WaitStep& s) { return consume({s.seconds, std::nullopt, 0, std::nullopt}); },
            [&](const KeyStep& s) { return expandKey(s, keyCode, consume); },
        },
        step);
}

} // namespace easytask
