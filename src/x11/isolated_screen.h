#pragma once

#include "system/keyboard_parsers.h"
#include "x11/input_recorder.h"
#include "x11/screen_player.h"

#include <QPoint>
#include <QProcess>
#include <QSize>

#include <vector>

namespace easytask {

/// A nested X server (Xephyr) with its own pointer and keyboard.
class IsolatedScreen : public QObject {
    Q_OBJECT

public:
    explicit IsolatedScreen(QString windowTitle, QObject* parent = nullptr);
    ~IsolatedScreen() override;

    /// Starts the screen if needed. Returns the error on failure.
    std::optional<QString> open(const QSize& size);
    void close();
    bool isOpen() const;
    /// Size requested when the screen was opened.
    QSize size() const { return size_; }
    ScreenPlayer& player() { return player_; }

    bool setKeyboard(const KeyboardLayout& keyboard);
    int keyCode(const QString& keysymName) const;
    /// Keeps the hotkeys from reaching the programs on the screen.
    void reserveKeys(const QStringList& keysymNames);
    std::optional<QString> play(std::vector<Step> steps, const PlaybackOptions& options);

    std::optional<QString> launch(const QString& command, const QString& workingDirectory);
    bool programRunning() const;
    bool hasWindow() const;
    /// Stretches the largest window over the screen so positions stay stable.
    void fitWindow();

    /// The next click only reports its position instead of reaching a program.
    bool beginPointPick();
    std::optional<QPoint> pollPointPick();
    void cancelPointPick();

signals:
    void inputCaptured(const easytask::CapturedInput& input);
    void closed();

private:
    struct Launched {
        std::unique_ptr<QProcess> process;
        qint64 group; ///< Outlives the first process, which may exit early.
    };

    void stopPrograms();
    std::optional<QString> startServer(const QSize& size);

    QString windowTitle_;
    QByteArray display_;
    QSize size_;
    std::unique_ptr<QProcess> server_;
    std::unique_ptr<Connection> control_;
    std::unique_ptr<InputRecorder> recorder_;
    std::vector<Launched> programs_;
    ScreenPlayer player_;
};

} // namespace easytask

Q_DECLARE_METATYPE(easytask::CapturedInput)
