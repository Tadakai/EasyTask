#pragma once

#include "x11/connection.h"

#include <QElapsedTimer>
#include <QString>

#include <memory>

namespace easytask {

/// Appends text to the title of the isolated screen window on the host display.
/// Purely cosmetic: does nothing when the window cannot be found.
class WindowTitle {
public:
    explicit WindowTitle(QString marker) : marker_(std::move(marker)) {}

    void show(const QString& suffix);

private:
    QString marker_;
    QString shown_;
    std::unique_ptr<Connection> connection_;
    unsigned long window_ = 0;
    QElapsedTimer sinceSearch_;
};

} // namespace easytask
