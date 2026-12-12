#pragma once

#include "core/macro_file.h"
#include "core/stopwatch.h"
#include "system/desktop_entry.h"
#include "x11/isolated_screen.h"

#include <chrono>

namespace easytask {

/// The macro being edited and the state of recording and playback.
class MacroSession : public QObject {
    Q_OBJECT

public:
    MacroSession(QString configPath, QString screenTitle, QObject* parent = nullptr);

    Settings& settings() { return macro_.settings; }
    const std::vector<Step>& steps() const { return macro_.steps; }
    IsolatedScreen& screen() { return screen_; }
    const Stopwatch& recordingClock() const { return recordingClock_; }
    const Stopwatch& playbackClock() const { return playbackClock_; }
    bool recording() const { return recordingClock_.running(); }
    bool playing() const { return playbackClock_.running(); }
    bool busy() const { return recording() || playing() || editing_; }
    void setEditing(bool editing) { editing_ = editing; }

    void toggleRecording();
    void togglePlayback();
    void applyHotkeys();
    /// Opens the screen if needed and starts the program inside it.
    void openProgram(const Program& program);

    /// Inserts after the given row, or at the end without one.
    void insertStep(const Step& step, std::optional<int> after);
    void replaceStep(int row, const Step& step);
    void removeStep(int row);
    void moveStep(int row, int offset);
    void clearSteps();

    /// Restores the previous session, keeping a backup of unreadable files.
    void restore();
    void persist();
    void saveAs(const QString& path);
    void loadFrom(const QString& path);

signals:
    void stepsChanged(int selectedRow);
    void settingsChanged(); ///< Every setting was replaced.
    void hotkeysChanged();
    void stateChanged();
    void stepStarted(int row);
    void statusChanged(const QString& text);
    void failed(const QString& message);

private:
    void handleInput(const CapturedInput& input);
    bool handleHotkey(const CapturedInput& input);
    void startRecording();
    void stopRecording();
    void startPlayback();
    void finishPlayback();
    void changed(int selectedRow);

    QString configPath_;
    Macro macro_;
    IsolatedScreen screen_;
    Stopwatch recordingClock_;
    Stopwatch playbackClock_;
    RecordingStep pending_;
    std::chrono::steady_clock::time_point lastHotkey_;
    bool editing_ = false;
    bool keepConfig_ = false; ///< The old file is unreadable and has no backup.
};

} // namespace easytask
