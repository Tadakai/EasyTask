#include "ui/clock_view.h"

#include "core/stopwatch.h"

#include <QCloseEvent>
#include <QFontDatabase>
#include <QGridLayout>
#include <QLabel>

namespace easytask {

ClockView::ClockView(QWidget* parent)
    : QWidget(parent), recording_(new QLabel), playback_(new QLabel) {
    auto* grid = new QGridLayout(this);
    QFont font = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    font.setPointSize(18);
    font.setBold(true);
    grid->addWidget(new QLabel(tr("Recording")), 0, 0, Qt::AlignCenter);
    grid->addWidget(new QLabel(tr("Playback")), 0, 1, Qt::AlignCenter);
    for (QLabel* label : {recording_, playback_}) {
        label->setFont(font);
        label->setAlignment(Qt::AlignCenter);
    }
    grid->addWidget(recording_, 1, 0);
    grid->addWidget(playback_, 1, 1);
    setTimes(0, 0);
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
