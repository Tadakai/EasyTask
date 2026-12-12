#include "ui/program_panel.h"

#include <QCompleter>
#include <QFileDialog>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QTimer>

namespace easytask {
namespace {

const QString runningPrefix = QStringLiteral("Running: ");

QComboBox* editableBox(const QStringList& items) {
    auto* box = new QComboBox;
    box->setEditable(true);
    box->addItems(items);
    return box;
}

} // namespace

void LazyComboBox::showPopup() {
    emit aboutToShow();
    QComboBox::showPopup();
}

ProgramPanel::ProgramPanel(MacroSession& session, QWidget* parent)
    : QGroupBox(tr("1. Choose the program (or type a command)"), parent), session_(session),
      program_(new LazyComboBox),
      size_(editableBox({"1024x768", "1280x720", "1600x900", "1920x1080"})),
      layout_(editableBox({"auto", "br", "us", "pt", "latam", "es"})) {
    program_->setEditable(true);
    program_->setInsertPolicy(QComboBox::NoInsert);
    program_->setMinimumContentsLength(30);
    program_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    auto* grid = new QGridLayout(this);
    grid->addWidget(program_, 0, 0, 1, 4);
    grid->addWidget(new QLabel(tr("Screen size")), 1, 0);
    grid->addWidget(size_, 1, 1);
    grid->addWidget(new QLabel(tr("Keyboard")), 1, 2);
    grid->addWidget(layout_, 1, 3);
    const auto button = [&](const QString& text, int row, int column, auto action) {
        auto* widget = new QPushButton(text);
        connect(widget, &QPushButton::clicked, this, action);
        grid->addWidget(widget, row, column, 1, 2);
    };
    button(tr("Open program"), 2, 0, [this] { open(); });
    button(tr("Fit window"), 2, 2, [this] { session_.screen().fitWindow(); });
    button(tr("Browse..."), 3, 0, [this] { browse(); });
    button(tr("Refresh list"), 3, 2, [this] { reload(); });
    connect(program_, &LazyComboBox::aboutToShow, this, &ProgramPanel::fillList);
    reload();
}

void ProgramPanel::reload() {
    programs_ = installedPrograms();
    fillList();
}

void ProgramPanel::fillList() {
    const QString text = program_->currentText();
    QStringList names;
    for (const QString& name : runningPrograms(programs_)) {
        names << runningPrefix + name;
    }
    for (const Program& program : programs_) {
        names << program.name;
    }
    program_->clear();
    program_->addItems(names);
    program_->completer()->setCompletionMode(QCompleter::PopupCompletion);
    program_->completer()->setFilterMode(Qt::MatchContains);
    program_->setEditText(text);
}

void ProgramPanel::showSettings() {
    const Settings& s = session_.settings();
    program_->setEditText(s.program);
    size_->setEditText(
        QStringLiteral("%1x%2").arg(s.screenSize.width()).arg(s.screenSize.height()));
    layout_->setEditText(s.layout);
}

Program ProgramPanel::chosen(const QString& text) const {
    for (const Program& program : programs_) {
        if (program.name == text) {
            return program;
        }
    }
    return {text, text, {}, {}};
}

void ProgramPanel::browse() {
    const QString path = QFileDialog::getOpenFileName(this, tr("Choose an executable"));
    if (path.isEmpty()) {
        return;
    }
    const QString quoted = '"' + path + '"';
    program_->setEditText(path.endsWith(".exe", Qt::CaseInsensitive) ? "wine " + quoted : quoted);
}

void ProgramPanel::open() {
    QString text = program_->currentText().trimmed();
    if (session_.busy() || text.isEmpty()) {
        return;
    }
    static const QRegularExpression size(R"(^(\d{3,4})x(\d{3,4})$)");
    const auto match = size.match(size_->currentText().trimmed());
    if (!match.hasMatch()) {
        QMessageBox::warning(this, tr("Screen size"), tr("Use the format 1280x720."));
        return;
    }
    if (text.startsWith(runningPrefix)) {
        text = text.mid(runningPrefix.size());
        program_->setEditText(text);
    }
    if (runningPrograms(programs_).contains(text) &&
        QMessageBox::warning(this, tr("Program already running"),
                             tr("Close it first, or it may open outside the isolated screen. "
                                "Press OK after closing it."),
                             QMessageBox::Ok | QMessageBox::Cancel) != QMessageBox::Ok) {
        return;
    }
    const QSize screenSize(match.captured(1).toInt(), match.captured(2).toInt());
    if (!restartIfResized(screenSize)) {
        return;
    }
    Settings& settings = session_.settings();
    settings.program = text;
    settings.screenSize = screenSize;
    settings.layout = layout_->currentText().trimmed();
    session_.persist();
    session_.openProgram(chosen(text));
    QTimer::singleShot(3000, this, [this] { session_.screen().fitWindow(); });
    QTimer::singleShot(6000, this, [this] { checkWindow(); });
}

bool ProgramPanel::restartIfResized(const QSize& size) {
    IsolatedScreen& screen = session_.screen();
    if (!screen.isOpen() || screen.size() == size) {
        return true;
    }
    if (QMessageBox::question(this, tr("Screen size"),
                              tr("A new size restarts the isolated screen and closes the "
                                 "programs on it. Continue?")) != QMessageBox::Yes) {
        return false;
    }
    screen.close();
    return true;
}

void ProgramPanel::checkWindow() {
    IsolatedScreen& screen = session_.screen();
    if (screen.isOpen() && !screen.hasWindow()) {
        const QString reason =
            screen.programRunning() ? tr("has not shown a window yet") : tr("closed by itself");
        emit session_.statusChanged(
            tr("The program %1. It may have opened outside the isolated screen.").arg(reason));
    }
}

} // namespace easytask
