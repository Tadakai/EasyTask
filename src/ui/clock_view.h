#pragma once

#include <QWidget>

class QLabel;

namespace easytask {

/// Shows the recording and playback times side by side.
class ClockView : public QWidget {
    Q_OBJECT

public:
    explicit ClockView(QWidget* parent = nullptr);

    void setTimes(double recordingSeconds, double playbackSeconds);
    /// Highlights the clock that is counting.
    void setActive(bool recording, bool playing);

signals:
    void closed();

protected:
    void closeEvent(QCloseEvent* event) override;

private:
    QLabel* recording_ = nullptr;
    QLabel* playback_ = nullptr;
};

} // namespace easytask
