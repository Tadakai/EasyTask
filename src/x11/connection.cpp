#include "x11/connection.h"

#include <QDebug>
#include <QString>

#include <poll.h>
#include <unistd.h>

#include <array>

#include "x11/xlib.h"

namespace easytask {
namespace {

int logProtocolError(Display* display, XErrorEvent* error) {
    std::array<char, 128> text{};
    XGetErrorText(display, error->error_code, text.data(), text.size());
    // Windows can vanish between being listed and being queried.
    if (error->error_code == BadWindow || error->error_code == BadDrawable) {
        qDebug("X11: %s", text.data());
    } else {
        qWarning("X11: %s (request %d)", text.data(), error->request_code);
    }
    return 0;
}

// The default handler exits; returning lets the per-display exit handler run.
int ignoreIOError(Display*) {
    qWarning("X11: lost the connection to a display");
    return 0;
}

void markLost(Display*, void* lost) {
    *static_cast<std::atomic<bool>*>(lost) = true;
}

} // namespace

Connection::Connection(const QByteArray& name) {
    static const bool handlersInstalled = [] {
        XInitThreads(); // needed before any other call on libX11 older than 1.8
        XSetErrorHandler(logProtocolError);
        XSetIOErrorHandler(ignoreIOError);
        return true;
    }();
    static_cast<void>(handlersInstalled);
    display_ = XOpenDisplay(name.isEmpty() ? nullptr : name.constData());
    if (display_ != nullptr) {
        // Without this Xlib ends the whole process when a display closes.
        XSetIOErrorExitHandler(display_, markLost, &lost_);
    }
}

Connection::~Connection() {
    if (usable()) {
        XCloseDisplay(display_);
    } else if (display_ != nullptr) {
        // XCloseDisplay can deadlock once the server is gone, so only the socket is released.
        ::close(ConnectionNumber(display_));
    }
}

bool Connection::usable() const {
    if (display_ == nullptr || lost_) {
        return false;
    }
    pollfd socket{ConnectionNumber(display_), POLLRDHUP, 0};
    return poll(&socket, 1, 0) == 0;
}

QString keysymName(unsigned long keysym) {
    const char* name = XKeysymToString(keysym);
    return name == nullptr ? QString() : QString::fromLatin1(name);
}

int keyCodeFor(const Connection& connection, const QString& keysymName) {
    const KeySym symbol = XStringToKeysym(keysymName.toLatin1().constData());
    if (symbol == NoSymbol || !connection.usable()) {
        return 0;
    }
    return XKeysymToKeycode(connection.get(), symbol);
}

} // namespace easytask
