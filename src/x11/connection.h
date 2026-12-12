#pragma once

#include <QByteArray>
#include <QString>

#include <atomic>

struct _XDisplay; // NOLINT(bugprone-reserved-identifier): Xlib's own tag name

namespace easytask {

/// Owns one X display connection and survives the server going away.
class Connection {
public:
    /// An empty name connects to the display in the DISPLAY variable.
    explicit Connection(const QByteArray& name = {});
    Connection(const Connection&) = delete;
    Connection& operator=(const Connection&) = delete;
    ~Connection();

    /// False if the connection failed or was lost.
    bool usable() const;
    _XDisplay* get() const { return display_; }

private:
    _XDisplay* display_ = nullptr;
    std::atomic<bool> lost_ = false;
};

/// Name of an X11 keysym value, or empty if unknown.
QString keysymName(unsigned long keysym);

/// Key code of an X11 keysym name, or zero if the layout does not have it.
int keyCodeFor(const Connection& connection, const QString& keysymName);

} // namespace easytask
