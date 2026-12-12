#pragma once

#include "core/step.h"

#include <cstddef>
#include <stop_token>

namespace easytask {

struct PlaybackOptions {
    int repeats = 1; ///< Zero repeats until stopped.
    double pauseSeconds = 1;
};

/// Performs the actions of a running macro.
class PlaybackSink {
public:
    PlaybackSink() = default;
    PlaybackSink(const PlaybackSink&) = delete;
    PlaybackSink& operator=(const PlaybackSink&) = delete;
    virtual ~PlaybackSink() = default;

    virtual void send(const Action& action) = 0;
    virtual int keyCode(const QString& key) = 0;
    virtual void stepStarted(std::size_t index, int round) = 0;
};

/// Runs the steps on the calling thread until they finish or a stop is requested.
/// Keys and buttons still held are released before returning, even on errors.
void runPlayback(const std::vector<Step>& steps, const PlaybackOptions& options,
                 const std::stop_token& stop, PlaybackSink& sink);

} // namespace easytask
