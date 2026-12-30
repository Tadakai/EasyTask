#include "ui/clock_view.h"

#include "core/stopwatch.h"

#include <QCloseEvent>
#include <QHBoxLayout>
#include <QLabel>

namespace easytask {

ClockView::ClockView(QWidget* parent)
    : QWidget(parent), recording_(new QLabel), playback_(new QLabel) {
    auto* row = new QHBoxLayout(this);
    for (QLabel* label : {recording_, playback_}) {
        label->setAlignment(Qt::AlignCenter);
        row->addWidget(label);
    }
    setActive(false, false);
    setTimes(0, 0);
}

void ClockView::setActive(bool recording, bool playing) {
    recording_->setEnabled(recording);
    playback_->setEnabled(playing);
}

void ClockView::closeEvent(QCloseEvent* event) {
    emit closed();
    QWidget::closeEvent(event);
}

void ClockView::setTimes(double recordingSeconds, double playbackSeconds) {
    recording_->setText(tr("Recording %1").arg(formatDuration(recordingSeconds)));
    playback_->setText(tr("Running %1").arg(formatDuration(playbackSeconds)));
}

} // namespace easytask
