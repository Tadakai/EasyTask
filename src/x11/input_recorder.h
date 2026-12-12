#pragma once

#include "core/step.h"
#include "x11/connection.h"

#include <chrono>
#include <functional>
#include <memory>
#include <thread>

namespace easytask {

/// An input event seen on a display, stamped when it was received.
struct CapturedInput {
    std::chrono::steady_clock::time_point when;
    InputEvent event; ///< `event.time` is left at zero.
};

/// Reports every keyboard and mouse event of a display from its own thread.
class InputRecorder {
public:
    using Callback = std::function<void(const CapturedInput&)>;

    InputRecorder(const QByteArray& display, Callback callback);
    InputRecorder(const InputRecorder&) = delete;
    InputRecorder& operator=(const InputRecorder&) = delete;
    ~InputRecorder();

    /// False when the XRecord extension could not be used.
    bool active() const { return context_ != 0; }

private:
    void run(const std::stop_token& stop);
    void processUntilStopped(const std::stop_token& stop);

    Connection control_;
    Connection data_;
    Callback callback_;
    unsigned long context_ = 0;
    std::jthread thread_;
};

} // namespace easytask
