#include "x11/input_recorder.h"

#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include <array>

#include <optional>

#include "x11/xlib.h"

namespace easytask {
namespace {

std::optional<EventType> eventType(int code) {
    switch (code) {
    case xcode::keyPress:
        return EventType::KeyPress;
    case xcode::keyRelease:
        return EventType::KeyRelease;
    case xcode::buttonPress:
        return EventType::ButtonPress;
    case xcode::buttonRelease:
        return EventType::ButtonRelease;
    case xcode::motion:
        return EventType::Motion;
    default:
        return std::nullopt;
    }
}

void deliver(XPointer closure, XRecordInterceptData* data) {
    const auto* callback = reinterpret_cast<const InputRecorder::Callback*>(closure); // NOLINT
    if (data->category == XRecordFromServer && data->client_swapped == 0 &&
        data->data_len * 4 >= sizeof(xEvent)) {
        const auto* raw = reinterpret_cast<const xEvent*>(data->data); // NOLINT
        if (const auto type = eventType(raw->u.u.type)) {
            const auto& pointer = raw->u.keyButtonPointer;
            (*callback)({std::chrono::steady_clock::now(),
                         {0, *type, raw->u.u.detail, pointer.rootX, pointer.rootY}});
        }
    }
    XRecordFreeData(data);
}

unsigned long createContext(Display* display) {
    int major = 0;
    int minor = 0;
    if (XRecordQueryVersion(display, &major, &minor) == 0) {
        return 0;
    }
    XRecordRange* range = XRecordAllocRange();
    if (range == nullptr) {
        return 0;
    }
    range->device_events.first = xcode::keyPress;
    range->device_events.last = xcode::motion;
    XRecordClientSpec clients = XRecordAllClients;
    const XRecordContext context = XRecordCreateContext(display, 0, &clients, 1, &range, 1);
    XFree(range);
    XSync(display, 0);
    return context;
}

} // namespace

InputRecorder::InputRecorder(const QByteArray& display, Callback callback)
    : control_(display), data_(display), callback_(std::move(callback)) {
    if (control_.usable() && data_.usable()) {
        context_ = createContext(control_.get());
    }
    if (context_ != 0) {
        thread_ = std::jthread([this](const std::stop_token& stop) { run(stop); });
    }
}

InputRecorder::~InputRecorder() {
    if (thread_.joinable()) {
        thread_.request_stop();
        thread_.join();
    }
    if (context_ != 0 && control_.usable()) {
        XRecordFreeContext(control_.get(), context_);
    }
}

void InputRecorder::processUntilStopped(const std::stop_token& stop) {
    const int wake = eventfd(0, EFD_CLOEXEC);
    {
        const std::stop_callback onStop(stop, [wake] { eventfd_write(wake, 1); });
        std::array<pollfd, 2> sources{
            {{ConnectionNumber(data_.get()), POLLIN, 0}, {wake, POLLIN, 0}}};
        // Without the wake descriptor the stop request has to be polled.
        const int timeoutMs = wake < 0 ? 20 : -1;
        XRecordProcessReplies(data_.get());
        while (!stop.stop_requested() && data_.usable()) {
            poll(sources.data(), sources.size(), timeoutMs);
            XRecordProcessReplies(data_.get());
        }
    }
    if (wake >= 0) {
        close(wake);
    }
}

void InputRecorder::run(const std::stop_token& stop) {
    auto* closure = reinterpret_cast<XPointer>(&callback_); // NOLINT
    if (XRecordEnableContextAsync(data_.get(), context_, deliver, closure) == 0) {
        qWarning("X11: input recording could not be enabled");
        return;
    }
    processUntilStopped(stop);
    if (control_.usable() && data_.usable()) {
        XRecordDisableContext(control_.get(), context_);
        XSync(control_.get(), 0);
        XRecordProcessReplies(data_.get());
    }
}

} // namespace easytask
