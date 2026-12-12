#pragma once

#include "core/playback.h"

#include <QObject>

#include <optional>
#include <thread>

namespace easytask {

/// Replays a macro on a display from a background thread.
class ScreenPlayer : public QObject {
    Q_OBJECT

public:
    using QObject::QObject;
    ~ScreenPlayer() override { stop(); }

    /// Starts a run, replacing any current one. Returns the error on failure.
    std::optional<QString> play(const QByteArray& display, std::vector<Step> steps,
                                const PlaybackOptions& options);
    /// Stops the current run and waits for it; `finished` is still delivered.
    void stop();

signals:
    void stepStarted(int index, int round);
    void finished();

private:
    std::jthread thread_;
    int run_ = 0;
};

} // namespace easytask
