#include "x11/isolated_screen.h"

#include "system/command.h"

#include <QElapsedTimer>
#include <QStandardPaths>
#include <QThread>

#include <signal.h> // NOLINT(modernize-deprecated-headers): POSIX kill
#include <unistd.h>

#include <cstdio>

namespace easytask {
namespace {

/// The reason Xephyr gave for not starting, without its keymap warnings.
QString startFailure(QProcess& server) {
    if (server.error() == QProcess::FailedToStart) {
        return server.errorString();
    }
    server.waitForFinished(500);
    QStringList lines;
    const QString log = QString::fromLocal8Bit(server.readAllStandardError());
    for (const QString& line : log.split('\n', Qt::SkipEmptyParts)) {
        if (!line.startsWith('>') && !line.contains("xkbcomp") && !line.trimmed().isEmpty()) {
            lines << line.trimmed();
        }
    }
    return lines.isEmpty() ? QStringLiteral("it reported no reason")
                           : lines.mid(qMax(0, lines.size() - 3)).join('\n');
}

/// Waits until no process of the group is left; false after a second.
bool groupStopped(QProcess& leader, pid_t group) {
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 1000) {
        leader.waitForFinished(0); // reaps the first process
        if (::kill(-group, 0) != 0) {
            return true;
        }
        QThread::msleep(20);
    }
    return false;
}

} // namespace

IsolatedScreen::IsolatedScreen(QString windowTitle, QObject* parent)
    : QObject(parent), windowTitle_(std::move(windowTitle)) {
    qRegisterMetaType<CapturedInput>();
}

IsolatedScreen::~IsolatedScreen() {
    disconnect(); // no signals while being destroyed
    close();
}

bool IsolatedScreen::isOpen() const {
    return server_ && server_->state() == QProcess::Running && control_ && control_->usable();
}

std::optional<QString> IsolatedScreen::startServer(const QSize& size) {
    constexpr int startTimeoutMs = 8000;
    server_ = std::make_unique<QProcess>();
    // Xephyr picks a free display number and writes it to standard output.
    server_->start("Xephyr",
                   {"-displayfd", "1", "-screen",
                    QStringLiteral("%1x%2").arg(size.width()).arg(size.height()), "-nolisten",
                    "tcp", "-noreset", "-no-host-grab", "-title", windowTitle_});
    QByteArray number;
    QElapsedTimer timer;
    timer.start();
    while (!number.endsWith('\n') && timer.elapsed() < startTimeoutMs &&
           server_->state() != QProcess::NotRunning) {
        server_->waitForReadyRead(100);
        number += server_->readAllStandardOutput();
    }
    bool valid = false;
    const int parsed = number.trimmed().toInt(&valid);
    if (!valid) {
        return QStringLiteral("Xephyr did not start: %1").arg(startFailure(*server_));
    }
    display_ = ':' + QByteArray::number(parsed);
    return std::nullopt;
}

std::optional<QString> IsolatedScreen::open(const QSize& size) {
    if (isOpen()) {
        return std::nullopt;
    }
    close();
    auto error = startServer(size);
    if (!error) {
        control_ = std::make_unique<Connection>(display_);
        recorder_ = std::make_unique<InputRecorder>(
            display_, [this](const CapturedInput& input) { emit inputCaptured(input); });
        if (!control_->usable() || !recorder_->active()) {
            error = QStringLiteral("Could not connect to the isolated screen");
        }
    }
    if (error) {
        close();
        return error;
    }
    size_ = size;
    const auto forward = [this] {
        std::fputs(server_->readAllStandardError().constData(), stderr);
    };
    connect(server_.get(), &QProcess::readyReadStandardError, this, forward);
    forward();
    connect(server_.get(), &QProcess::finished, this, [this] {
        player_.stop();
        stopPrograms();
        emit closed();
    });
    return std::nullopt;
}

void IsolatedScreen::close() {
    player_.stop();
    stopPrograms();
    recorder_.reset();
    control_.reset();
    if (server_) {
        server_->disconnect(this);
        server_->terminate();
        if (!server_->waitForFinished(3000)) {
            server_->kill();
            server_->waitForFinished(1000);
        }
        server_.reset();
    }
    display_.clear();
}

void IsolatedScreen::stopPrograms() {
    for (const auto& [process, id] : programs_) {
        const auto group = static_cast<pid_t>(id);
        if (group > 0 && ::kill(-group, SIGTERM) == 0 && !groupStopped(*process, group)) {
            ::kill(-group, SIGKILL);
            groupStopped(*process, group);
        }
    }
    programs_.clear();
}

std::optional<QString> IsolatedScreen::play(std::vector<Step> steps,
                                            const PlaybackOptions& options) {
    if (!isOpen()) {
        return QStringLiteral("The isolated screen is not open");
    }
    return player_.play(display_, std::move(steps), options);
}

int IsolatedScreen::keyCode(const QString& keysymName) const {
    return control_ ? keyCodeFor(*control_, keysymName) : 0;
}

bool IsolatedScreen::setKeyboard(const KeyboardLayout& keyboard) {
    if (!isOpen() || QStandardPaths::findExecutable("setxkbmap").isEmpty()) {
        return false;
    }
    QStringList arguments{"-display", QString::fromLatin1(display_), "-layout", keyboard.layout};
    if (!keyboard.variant.isEmpty()) {
        arguments << "-variant" << keyboard.variant;
    }
    // The timeout keeps a stuck command from freezing the window.
    const bool applied = runCommand("setxkbmap", arguments).has_value();
    // A new connection reads the new key map.
    control_ = std::make_unique<Connection>(display_);
    return applied;
}

} // namespace easytask
