#include "x11/isolated_screen.h"

#include "system/environment.h"

#include <QFileInfo>

#include <signal.h> // NOLINT(modernize-deprecated-headers): POSIX kill
#include <unistd.h>

#include "x11/xlib.h"

namespace easytask {
namespace {

/// The largest visible top-level window, or zero.
Window largestWindow(Display* display) {
    Window root = 0;
    Window parent = 0;
    Window* children = nullptr;
    unsigned int count = 0;
    Window largest = 0;
    long largestArea = 0;
    if (XQueryTree(display, DefaultRootWindow(display), &root, &parent, &children, &count) == 0) {
        return 0;
    }
    for (unsigned int i = 0; i < count; ++i) {
        XWindowAttributes attributes{};
        if (XGetWindowAttributes(display, children[i], &attributes) != 0 &&
            attributes.map_state == IsViewable) {
            const long area = static_cast<long>(attributes.width) * attributes.height;
            if (area > largestArea) {
                largest = children[i];
                largestArea = area;
            }
        }
    }
    if (children != nullptr) {
        XFree(children);
    }
    return largest;
}

/// Makes flatpak use X11 so the application stays inside the screen.
void forceFlatpakX11(QStringList& parts) {
    const qsizetype run = parts.indexOf("run");
    if (QFileInfo(parts.first()).fileName() == "flatpak" && run > 0) {
        for (const auto* option :
             {"--socket=x11", "--nosocket=fallback-x11", "--nosocket=wayland"}) {
            parts.insert(run + 1, QLatin1String(option));
        }
    }
}

} // namespace

std::optional<QString> IsolatedScreen::launch(const QString& command,
                                              const QString& workingDirectory) {
    QStringList parts = QProcess::splitCommand(command);
    if (!isOpen() || parts.isEmpty()) {
        return QStringLiteral("There is no screen or command to run");
    }
    forceFlatpakX11(parts);
    auto program = std::make_unique<QProcess>();
    program->setProcessEnvironment(isolatedEnvironment(QString::fromLatin1(display_),
                                                       QProcessEnvironment::systemEnvironment()));
    program->setProcessChannelMode(QProcess::ForwardedChannels);
    if (QFileInfo(workingDirectory).isDir()) {
        program->setWorkingDirectory(workingDirectory);
    }
    // Its own process group, so helpers it starts are stopped with it.
    program->setChildProcessModifier([] { ::setsid(); });
    const QString executable = parts.takeFirst();
    program->start(executable, parts);
    if (!program->waitForStarted(3000)) {
        return QStringLiteral("Could not start %1: %2").arg(executable, program->errorString());
    }
    const qint64 group = program->processId();
    programs_.push_back({std::move(program), group});
    return std::nullopt;
}

bool IsolatedScreen::programRunning() const {
    return !programs_.empty() && programs_.back().process->state() != QProcess::NotRunning;
}

bool IsolatedScreen::hasWindow() const {
    return isOpen() && largestWindow(control_->get()) != 0;
}

void IsolatedScreen::fitWindow() {
    if (!isOpen()) {
        return;
    }
    Display* display = control_->get();
    if (const Window window = largestWindow(display)) {
        const int screen = DefaultScreen(display);
        XSetWindowBorderWidth(display, window, 0);
        XMoveResizeWindow(display, window, 0, 0, DisplayWidth(display, screen),
                          DisplayHeight(display, screen));
        XSync(display, 0);
    }
}

void IsolatedScreen::reserveKeys(const QStringList& keysymNames) {
    if (!isOpen()) {
        return;
    }
    Display* display = control_->get();
    const Window root = DefaultRootWindow(display);
    XUngrabKey(display, AnyKey, AnyModifier, root);
    for (const QString& name : keysymNames) {
        if (const int code = keyCode(name)) {
            XGrabKey(display, code, AnyModifier, root, 1, GrabModeAsync, GrabModeAsync);
        }
    }
    XSync(display, 0);
}

bool IsolatedScreen::beginPointPick() {
    if (!isOpen()) {
        return false;
    }
    Display* display = control_->get();
    const int status =
        XGrabPointer(display, DefaultRootWindow(display), 0, ButtonPressMask | ButtonReleaseMask,
                     GrabModeAsync, GrabModeAsync, 0, 0, CurrentTime);
    XSync(display, 0);
    return status == GrabSuccess;
}

std::optional<QPoint> IsolatedScreen::pollPointPick() {
    while (isOpen() && XPending(control_->get()) > 0) {
        XEvent event{};
        XNextEvent(control_->get(), &event);
        if (event.type == xcode::buttonRelease) {
            cancelPointPick();
            return QPoint(event.xbutton.x_root, event.xbutton.y_root);
        }
    }
    return std::nullopt;
}

void IsolatedScreen::cancelPointPick() {
    if (isOpen()) {
        XUngrabPointer(control_->get(), CurrentTime);
        XSync(control_->get(), 0);
    }
}

} // namespace easytask
