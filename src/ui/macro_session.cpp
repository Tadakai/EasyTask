#include "ui/macro_session.h"

#include "system/keyboard_detect.h"

#include <QFile>

#include <algorithm>

namespace easytask {

MacroSession::MacroSession(QString configPath, QString screenTitle, QObject* parent)
    : QObject(parent), configPath_(std::move(configPath)), screen_(std::move(screenTitle)) {
    connect(&screen_, &IsolatedScreen::inputCaptured, this, &MacroSession::handleInput);
    connect(&screen_, &IsolatedScreen::closed, this, [this] {
        stopRecording();
        emit statusChanged(tr("The isolated screen was closed."));
    });
    connect(&screen_.player(), &ScreenPlayer::finished, this, &MacroSession::finishPlayback);
    connect(&screen_.player(), &ScreenPlayer::stepStarted, this, [this](int row, int round) {
        const QString total = macro_.settings.repeatForever
                                  ? QStringLiteral("∞")
                                  : QString::number(macro_.settings.repeats);
        emit stepStarted(row);
        emit statusChanged(
            tr("Running: round %1 of %2, step %3").arg(round).arg(total).arg(row + 1));
    });
}

void MacroSession::toggleRecording() {
    if (playing() || editing_) {
        return;
    }
    if (recording()) {
        stopRecording();
    } else {
        startRecording();
    }
}

void MacroSession::startRecording() {
    if (!screen_.isOpen()) {
        emit failed(tr("Open a program first."));
        return;
    }
    pending_ = {};
    recordingClock_.start();
    emit statusChanged(tr("Recording: act inside the isolated screen."));
    emit stateChanged();
}

void MacroSession::stopRecording() {
    if (!recording()) {
        return;
    }
    pending_.duration = recordingClock_.stop();
    emit statusChanged(tr("Recording finished: %1 events.").arg(pending_.events.size()));
    if (!pending_.events.empty()) {
        macro_.steps.emplace_back(std::move(pending_));
        changed(static_cast<int>(macro_.steps.size()) - 1);
    }
    emit stateChanged();
}

void MacroSession::togglePlayback() {
    if (playing()) {
        screen_.player().stop();
    } else if (!recording() && !editing_) {
        startPlayback();
    }
}

void MacroSession::startPlayback() {
    if (!screen_.isOpen() || macro_.steps.empty()) {
        emit failed(tr("Open a program and record or add steps first."));
        return;
    }
    const Settings& s = macro_.settings;
    const PlaybackOptions options{s.repeatForever ? 0 : s.repeats, s.pauseSeconds};
    if (const auto error = screen_.play(macro_.steps, options)) {
        emit failed(*error);
        return;
    }
    playbackClock_.start();
    persist();
    emit stateChanged();
}

void MacroSession::finishPlayback() {
    playbackClock_.stop();
    emit statusChanged(tr("Macro stopped."));
    emit stateChanged();
}

bool MacroSession::handleHotkey(const CapturedInput& input) {
    const InputEvent& event = input.event;
    if (event.type != EventType::KeyPress && event.type != EventType::KeyRelease) {
        return false;
    }
    const bool record = event.detail == screen_.keyCode(macro_.settings.recordKey);
    const bool play = event.detail == screen_.keyCode(macro_.settings.playKey);
    if (!record && !play) {
        return false;
    }
    if (event.type == EventType::KeyPress) {
        // Holding the key repeats it, so presses close together count once.
        const bool repeated = input.when - lastHotkey_ < std::chrono::milliseconds(400);
        lastHotkey_ = input.when;
        if (!repeated) {
            record ? toggleRecording() : togglePlayback();
        }
    }
    return true;
}

void MacroSession::handleInput(const CapturedInput& input) {
    if (handleHotkey(input) || !recording()) {
        return;
    }
    InputEvent event = input.event;
    event.time = recordingClock_.secondsAt(input.when);
    const double previous = pending_.events.empty() ? 0 : pending_.events.back().time;
    if (event.time >= previous) {
        pending_.events.push_back(event);
    }
}

void MacroSession::applyHotkeys() {
    screen_.reserveKeys({macro_.settings.recordKey, macro_.settings.playKey});
}

void MacroSession::openProgram(const Program& program) {
    if (const auto error = screen_.open(macro_.settings.screenSize)) {
        emit failed(*error);
        return;
    }
    KeyboardLayout keyboard{macro_.settings.layout, {}};
    if (keyboard.layout == "auto") {
        keyboard = detectKeyboardLayout().keyboard;
    }
    const bool applied = screen_.setKeyboard(keyboard);
    applyHotkeys();
    if (const auto error = screen_.launch(program.command, program.workingDirectory)) {
        emit failed(*error);
        return;
    }
    const QString name = applied ? (keyboard.layout + ' ' + keyboard.variant).trimmed()
                                 : tr("default (setxkbmap failed)");
    emit statusChanged(tr("Keyboard: %1. Move the isolated screen to another monitor.").arg(name));
}

void MacroSession::changed(int selectedRow) {
    persist();
    emit stepsChanged(selectedRow);
}

void MacroSession::insertStep(const Step& step, std::optional<int> after) {
    const int count = static_cast<int>(macro_.steps.size());
    const int row = after ? std::clamp(*after + 1, 0, count) : count;
    macro_.steps.insert(macro_.steps.begin() + row, step);
    changed(row);
}

void MacroSession::replaceStep(int row, const Step& step) {
    macro_.steps.at(static_cast<std::size_t>(row)) = step;
    changed(row);
}

void MacroSession::removeStep(int row) {
    if (row < 0 || row >= static_cast<int>(macro_.steps.size())) {
        return;
    }
    macro_.steps.erase(macro_.steps.begin() + row);
    changed(std::min(row, static_cast<int>(macro_.steps.size()) - 1));
}

void MacroSession::moveStep(int row, int offset) {
    const int count = static_cast<int>(macro_.steps.size());
    if (row < 0 || row >= count || row + offset < 0 || row + offset >= count) {
        return;
    }
    const auto first = macro_.steps.begin();
    std::iter_swap(first + row, first + row + offset);
    changed(row + offset);
}

void MacroSession::clearSteps() {
    macro_.steps.clear();
    changed(-1);
}

void MacroSession::restore() {
    if (!QFile::exists(configPath_)) {
        return;
    }
    LoadResult result = loadMacro(configPath_);
    if (!result.macro || result.skippedSteps > 0) {
        const QString backup = configPath_ + ".bak";
        QFile::remove(backup);
        const bool copied = QFile::copy(configPath_, backup);
        keepConfig_ = !copied;
        emit failed(tr("Part of the previous session could not be read. %1")
                        .arg(copied ? tr("A copy was kept at %1").arg(backup)
                                    : tr("It could not be backed up, so it will not be "
                                         "overwritten.")));
    }
    if (result.macro) {
        macro_ = std::move(*result.macro);
        emit settingsChanged();
        emit stepsChanged(-1);
    }
}

void MacroSession::persist() {
    if (!keepConfig_) {
        saveAs(configPath_);
    }
}

void MacroSession::saveAs(const QString& path) {
    if (const auto error = saveMacro(path, macro_)) {
        emit failed(tr("Could not save %1: %2").arg(path, *error));
    }
}

void MacroSession::loadFrom(const QString& path) {
    LoadResult result = loadMacro(path);
    if (!result.macro) {
        emit failed(tr("Could not open the macro: %1").arg(result.error));
        return;
    }
    macro_ = std::move(*result.macro);
    applyHotkeys();
    emit settingsChanged();
    changed(-1);
    emit statusChanged(tr("Macro opened: %1 steps, %2 skipped.")
                           .arg(macro_.steps.size())
                           .arg(result.skippedSteps));
}

} // namespace easytask
