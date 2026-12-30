#include "ui/program_panel.h"

#include <QCompleter>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QRegularExpression>
#include <QTimer>
#include <QVBoxLayout>

namespace easytask {
namespace {

const QString runningPrefix = QStringLiteral("Running: ");

} // namespace

void LazyComboBox::showPopup() {
    emit aboutToShow();
    QComboBox::showPopup();
}

ProgramPanel::ProgramPanel(MacroSession& session, QWidget* parent)
    : QWidget(parent), session_(session), program_(new LazyComboBox), size_(new QComboBox),
      layout_(new QComboBox) {
    program_->setEditable(true);
    program_->setInsertPolicy(QComboBox::NoInsert);
    program_->setMinimumContentsLength(20);
    program_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    program_->lineEdit()->setPlaceholderText(tr("Search a program or type a command"));
    size_->setEditable(true);
    size_->addItems({"1024x768", "1280x720", "1600x900", "1920x1080"});
    size_->setToolTip(tr("Screen size"));
    layout_->addItems(keyboardLayouts);
    layout_->setToolTip(tr("Keyboard layout"));
    auto* column = new QVBoxLayout(this);
    column->setContentsMargins(0, 0, 0, 0);
    column->addLayout(buildProgramRow());
    column->addLayout(buildScreenRow());
    connect(program_, &LazyComboBox::aboutToShow, this, &ProgramPanel::fillList);
    reload();
}

QHBoxLayout* ProgramPanel::buildProgramRow() {
    auto* row = new QHBoxLayout;
    auto* browseButton = new QPushButton(tr("Browse..."));
    auto* refresh = new QPushButton(tr("Refresh"));
    browseButton->setToolTip(tr("Choose an executable file"));
    refresh->setToolTip(tr("Look for installed programs again"));
    connect(browseButton, &QPushButton::clicked, this, &ProgramPanel::browse);
    connect(refresh, &QPushButton::clicked, this, &ProgramPanel::reload);
    row->addWidget(program_, 1);
    row->addWidget(browseButton);
    row->addWidget(refresh);
    return row;
}

QHBoxLayout* ProgramPanel::buildScreenRow() {
    auto* row = new QHBoxLayout;
    auto* fit = new QPushButton(tr("Fit window"));
    auto* openButton = new QPushButton(tr("Open program"));
    fit->setToolTip(tr("Stretch the program over the isolated screen"));
    connect(fit, &QPushButton::clicked, this, [this] { session_.screen().fitWindow(); });
    connect(openButton, &QPushButton::clicked, this, &ProgramPanel::open);
    row->addWidget(size_);
    row->addWidget(layout_);
    row->addWidget(fit);
    row->addWidget(openButton, 1);
    return row;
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
    layout_->setCurrentText(s.layout);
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
    settings.layout = layout_->currentText();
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
