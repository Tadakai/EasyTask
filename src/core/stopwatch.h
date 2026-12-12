#pragma once

#include <QString>

#include <chrono>
#include <functional>
#include <optional>

namespace easytask {

/// Elapsed time of a recording or a run. Keeps the last total after stopping.
class Stopwatch {
public:
    using Clock = std::chrono::steady_clock;
    using Now = std::function<Clock::time_point()>;

    explicit Stopwatch(Now now = &Clock::now) : now_(std::move(now)) {}

    void start() {
        start_ = now_();
        total_ = 0;
    }

    double stop() {
        total_ = elapsed();
        start_.reset();
        return total_;
    }

    bool running() const { return start_.has_value(); }

    /// Seconds since the given time point, measured from the start.
    double secondsAt(Clock::time_point when) const {
        return start_ ? std::chrono::duration<double>(when - *start_).count() : 0;
    }

    double elapsed() const { return start_ ? secondsAt(now_()) : total_; }

private:
    Now now_;
    std::optional<Clock::time_point> start_;
    double total_ = 0;
};

/// Formats seconds as HH:MM:SS.t
inline QString formatDuration(double seconds) {
    const auto tenths = static_cast<long long>(seconds * 10);
    return QStringLiteral("%1:%2:%3.%4")
        .arg(tenths / 36000, 2, 10, QLatin1Char('0'))
        .arg(tenths / 600 % 60, 2, 10, QLatin1Char('0'))
        .arg(tenths / 10 % 60, 2, 10, QLatin1Char('0'))
        .arg(tenths % 10);
}

} // namespace easytask
