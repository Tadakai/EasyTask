#pragma once

#include <QPoint>
#include <QString>

#include <functional>
#include <optional>
#include <variant>
#include <vector>

namespace easytask {

enum class EventType { KeyPress, KeyRelease, ButtonPress, ButtonRelease, Motion };

/// One captured input event; `detail` is a key code or a button number.
struct InputEvent {
    double time = 0;
    EventType type = EventType::Motion;
    int detail = 0;
    int x = 0;
    int y = 0;
};

enum class MouseButton { Left = 1, Middle = 2, Right = 3 };
enum class RepeatMode { Clicks, Seconds, UntilStopped };

struct RecordingStep {
    std::vector<InputEvent> events;
    double duration = 0; ///< Includes the idle time after the last event.
};

struct ClickStep {
    MouseButton button = MouseButton::Left;
    int x = 0;
    int y = 0;
    int times = 1;
};

struct AutoClickStep {
    MouseButton button = MouseButton::Left;
    int x = 0;
    int y = 0;
    int intervalMs = 100;
    RepeatMode mode = RepeatMode::Seconds;
    double amount = 10; ///< Clicks or seconds, depending on `mode`.
};

struct WaitStep {
    double seconds = 1;
};

struct KeyStep {
    QString key = QStringLiteral("space"); ///< X11 keysym name.
    int times = 1;
};

using Step = std::variant<RecordingStep, ClickStep, AutoClickStep, WaitStep, KeyStep>;

/// One thing to do after waiting `delay` seconds. No type means "only wait".
struct Action {
    double delay = 0;
    std::optional<EventType> type;
    int detail = 0;
    std::optional<QPoint> position;
};

using KeyResolver = std::function<int(const QString&)>;
/// Receives each action; returning false stops the expansion.
using ActionConsumer = std::function<bool(const Action&)>;

constexpr int minimumIntervalMs = 10;

/// Returns the line shown to the user for a step.
QString describe(const Step& step);

/// Returns why the step is invalid, or nothing when it can run.
std::optional<QString> validate(const Step& step);

/// Expands a step into actions. Returns false if the consumer stopped it.
bool forEachAction(const Step& step, const KeyResolver& keyCode, const ActionConsumer& consume);

} // namespace easytask
