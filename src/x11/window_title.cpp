#include "x11/window_title.h"

#include "x11/xlib.h"

namespace easytask {
namespace {

/// Searches a few levels for the window whose name starts with the marker.
Window findWindow(Display* display, Window window, const QString& marker, int depth) {
    char* name = nullptr;
    if (XFetchName(display, window, &name) != 0 && name != nullptr) {
        const bool matches = QString::fromLatin1(name).startsWith(marker);
        XFree(name);
        if (matches) {
            return window;
        }
    }
    Window root = 0;
    Window parent = 0;
    Window* children = nullptr;
    unsigned int count = 0;
    Window found = 0;
    if (depth > 0 && XQueryTree(display, window, &root, &parent, &children, &count) != 0) {
        for (unsigned int i = 0; i < count && found == 0; ++i) {
            found = findWindow(display, children[i], marker, depth - 1);
        }
    }
    if (children != nullptr) {
        XFree(children);
    }
    return found;
}

void setName(Display* display, Window window, const QString& title) {
    const QByteArray utf8 = title.toUtf8();
    const QByteArray latin = title.toLatin1();
    const auto bytes = [](const QByteArray& value) {
        return reinterpret_cast<const unsigned char*>(value.constData()); // NOLINT
    };
    XChangeProperty(display, window, XInternAtom(display, "_NET_WM_NAME", 0),
                    XInternAtom(display, "UTF8_STRING", 0), 8, PropModeReplace, bytes(utf8),
                    static_cast<int>(utf8.size()));
    XChangeProperty(display, window, XA_WM_NAME, XA_STRING, 8, PropModeReplace, bytes(latin),
                    static_cast<int>(latin.size()));
    XSync(display, 0);
}

} // namespace

void WindowTitle::show(const QString& suffix) {
    const QString title = suffix.isEmpty() ? marker_ : marker_ + ' ' + suffix;
    if (title == shown_) {
        return;
    }
    if (!connection_) {
        connection_ = std::make_unique<Connection>();
    }
    if (!connection_->usable()) {
        return;
    }
    Display* display = connection_->get();
    XWindowAttributes attributes{};
    if (window_ == 0 || XGetWindowAttributes(display, window_, &attributes) == 0) {
        // Walking the window tree is costly, so a missing window is retried once a second.
        if (sinceSearch_.isValid() && sinceSearch_.elapsed() < 1000) {
            return;
        }
        sinceSearch_.start();
        window_ = findWindow(display, DefaultRootWindow(display), marker_, 3);
    }
    if (window_ != 0) {
        setName(display, window_, title);
        shown_ = title;
    }
}

} // namespace easytask
