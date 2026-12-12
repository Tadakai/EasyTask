#include "x11/screen_player.h"

#include "x11/connection.h"

#include <QHash>
#include <QMetaObject>

#include <exception>
#include <memory>

#include "x11/xlib.h"

namespace easytask {
namespace {

class XTestSink : public PlaybackSink {
public:
    using Report = std::function<void(int, int)>;

    XTestSink(const QByteArray& display, QHash<QString, int> keyCodes, Report report)
        : connection_(display), keyCodes_(std::move(keyCodes)), report_(std::move(report)) {}

    void send(const Action& action) override {
        if (!connection_.usable() || !action.type) {
            return;
        }
        Display* display = connection_.get();
        if (action.position) {
            XTestFakeMotionEvent(display, -1, action.position->x(), action.position->y(), 0);
        }
        if (*action.type == EventType::KeyPress || *action.type == EventType::KeyRelease) {
            XTestFakeKeyEvent(display, action.detail, *action.type == EventType::KeyPress, 0);
        } else if (*action.type != EventType::Motion) {
            XTestFakeButtonEvent(display, action.detail, *action.type == EventType::ButtonPress, 0);
        }
        XSync(display, 0);
    }

    int keyCode(const QString& key) override { return keyCodes_.value(key); }

    void stepStarted(std::size_t index, int round) override {
        report_(static_cast<int>(index), round);
    }

private:
    Connection connection_;
    QHash<QString, int> keyCodes_;
    Report report_;
};

/// Resolves every key up front so a run never fails halfway.
std::optional<QString> resolveKeys(const QByteArray& display, const std::vector<Step>& steps,
                                   QHash<QString, int>& codes) {
    const Connection connection(display);
    if (!connection.usable()) {
        return QStringLiteral("The isolated screen is not available");
    }
    for (const Step& step : steps) {
        if (const auto* key = std::get_if<KeyStep>(&step)) {
            const int code = keyCodeFor(connection, key->key);
            if (code == 0) {
                return QStringLiteral("The key \"%1\" does not exist in this layout").arg(key->key);
            }
            codes.insert(key->key, code);
        }
    }
    return std::nullopt;
}

} // namespace

std::optional<QString> ScreenPlayer::play(const QByteArray& display, std::vector<Step> steps,
                                          const PlaybackOptions& options) {
    stop();
    QHash<QString, int> codes;
    if (auto error = resolveKeys(display, steps, codes)) {
        return error;
    }
    const int run = ++run_;
    // Posting to this object's thread lets results of replaced runs be ignored.
    const auto post = [this, run](auto&& emitSignal) {
        QMetaObject::invokeMethod(
            this,
            [this, run, emitSignal] {
                if (run == run_) {
                    emitSignal();
                }
            },
            Qt::QueuedConnection);
    };
    thread_ = std::jthread([this, display, steps = std::move(steps), options, codes,
                            post](const std::stop_token& stopToken) {
        try {
            XTestSink sink(display, codes, [this, post](int index, int round) {
                post([this, index, round] { emit stepStarted(index, round); });
            });
            runPlayback(steps, options, stopToken, sink);
        } catch (const std::exception& error) {
            qWarning("Playback failed: %s", error.what());
        }
        post([this] { emit finished(); });
    });
    return std::nullopt;
}

void ScreenPlayer::stop() {
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
}

} // namespace easytask
