#include "core/playback.h"

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <set>

namespace easytask {
namespace {

using Clock = std::chrono::steady_clock;

constexpr double minimumPauseSeconds = 0.05; // keeps an empty macro from spinning
constexpr auto maximumLag = std::chrono::milliseconds(100);

Clock::duration seconds(double value) {
    return std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(value));
}

/// Waits until the deadline; returns false if a stop was requested.
bool sleepUntil(const std::stop_token& stop, Clock::time_point deadline) {
    std::mutex mutex;
    std::condition_variable_any condition;
    std::unique_lock lock(mutex);
    condition.wait_until(lock, stop, deadline, [] { return false; });
    return !stop.stop_requested();
}

/// Remembers what is held down so it can be released.
class HeldInputs {
public:
    explicit HeldInputs(PlaybackSink& sink) : sink_(sink) {}
    HeldInputs(const HeldInputs&) = delete;
    HeldInputs& operator=(const HeldInputs&) = delete;
    ~HeldInputs() { release(); }

    void track(const Action& action) {
        if (action.type == EventType::KeyPress) {
            keys_.insert(action.detail);
        } else if (action.type == EventType::KeyRelease) {
            keys_.erase(action.detail);
        } else if (action.type == EventType::ButtonPress) {
            buttons_.insert(action.detail);
        } else if (action.type == EventType::ButtonRelease) {
            buttons_.erase(action.detail);
        }
    }

    void release() {
        for (const int key : keys_) {
            sink_.send({0, EventType::KeyRelease, key, std::nullopt});
        }
        for (const int button : buttons_) {
            sink_.send({0, EventType::ButtonRelease, button, std::nullopt});
        }
        keys_.clear();
        buttons_.clear();
    }

private:
    PlaybackSink& sink_;
    std::set<int> keys_;
    std::set<int> buttons_;
};

bool runRound(const std::vector<Step>& steps, int round, const std::stop_token& stop,
              PlaybackSink& sink, HeldInputs& held) {
    auto next = Clock::now();
    const KeyResolver keyCode = [&](const QString& key) { return sink.keyCode(key); };
    const ActionConsumer perform = [&](const Action& action) {
        // Absolute deadlines keep delays from accumulating.
        next = std::max(next + seconds(action.delay), Clock::now() - maximumLag);
        if (!sleepUntil(stop, next)) {
            return false;
        }
        if (action.type) {
            sink.send(action);
            held.track(action);
        }
        return true;
    };
    for (std::size_t index = 0; index < steps.size(); ++index) {
        if (stop.stop_requested()) {
            return false;
        }
        sink.stepStarted(index, round);
        if (!forEachAction(steps[index], keyCode, perform)) {
            return false;
        }
    }
    return true;
}

} // namespace

void runPlayback(const std::vector<Step>& steps, const PlaybackOptions& options,
                 const std::stop_token& stop, PlaybackSink& sink) {
    HeldInputs held(sink);
    const auto pause = seconds(std::max(options.pauseSeconds, minimumPauseSeconds));
    for (int round = 1; !stop.stop_requested(); ++round) {
        if (!runRound(steps, round, stop, sink, held)) {
            return;
        }
        held.release();
        const bool last = options.repeats != 0 && round >= options.repeats;
        if (last || !sleepUntil(stop, Clock::now() + pause)) {
            return;
        }
    }
}

} // namespace easytask
