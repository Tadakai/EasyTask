#include "ui/clock_view.h"

#include "core/stopwatch.h"
#include "ui/theme.h"

#include <QCloseEvent>
#include <QGridLayout>
#include <QLabel>

namespace easytask {

ClockView::ClockView(QWidget* parent)
    : QWidget(parent), recording_(new QLabel), playback_(new QLabel) {
    auto* grid = new QGridLayout(this);
    grid->addWidget(hintLabel(tr("Recording time")), 0, 0, Qt::AlignCenter);
    grid->addWidget(hintLabel(tr("Running time")), 0, 1, Qt::AlignCenter);
    for (QLabel* label : {recording_, playback_}) {
        label->setAlignment(Qt::AlignCenter);
        setRole(label, "clock");
    }
    grid->addWidget(recording_, 1, 0);
    grid->addWidget(playback_, 1, 1);
    setTimes(0, 0);
}

void ClockView::setActive(bool recording, bool playing) {
    setRole(recording_, recording ? "clockRecording" : "clock");
    setRole(playback_, playing ? "clockPlaying" : "clock");
}

void ClockView::closeEvent(QCloseEvent* event) {
    emit closed();
    QWidget::closeEvent(event);
}

void ClockView::setTimes(double recordingSeconds, double playbackSeconds) {
    recording_->setText(formatDuration(recordingSeconds));
    playback_->setText(formatDuration(playbackSeconds));
}

} // namespace easytask
