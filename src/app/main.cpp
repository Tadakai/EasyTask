#include "system/environment.h"
#include "system/keyboard_detect.h"
#include "system/program_catalog.h"
#include "ui/main_window.h"
#include "ui/theme.h"

#include <QApplication>
#include <QSocketNotifier>
#include <QStandardPaths>
#include <QTextStream>

#include <array>
#include <csignal>
#include <unistd.h>

namespace {

using namespace easytask;

std::array<int, 2> signalPipe{-1, -1};

void onSignal(int) {
    const char byte = 1;
    // Only async-signal-safe calls are allowed here.
    // A full pipe already has a pending wake-up, so a failed write can be ignored.
    [[maybe_unused]] const auto written = ::write(signalPipe[1], &byte, 1);
}

/// Makes Ctrl+C, kill and closing the terminal close the window, so the isolated screen is stopped
/// too.
void closeOnSignals(QWidget& window) {
    if (::pipe(signalPipe.data()) != 0) {
        qWarning("Signal handling is not available");
        return;
    }
    auto* notifier = new QSocketNotifier(signalPipe[0], QSocketNotifier::Read, &window);
    QObject::connect(notifier, &QSocketNotifier::activated, &window, [&window] {
        window.close();
        QCoreApplication::quit();
    });
    std::signal(SIGINT, onSignal);
    std::signal(SIGTERM, onSignal);
    std::signal(SIGHUP, onSignal); // the terminal was closed
}

/// Prints what was detected on this system.
int check(int argc, char** argv) {
    const QCoreApplication application(argc, argv);
    QTextStream out(stdout);
    const auto environment = QProcessEnvironment::systemEnvironment();
    out << "Desktop: " << desktopName(environment) << '\n';
    out << "DISPLAY (XWayland): " << environment.value("DISPLAY", "empty") << '\n';
    out << "Xephyr: " << QStandardPaths::findExecutable("Xephyr") << '\n';
    out << "setxkbmap: " << QStandardPaths::findExecutable("setxkbmap") << '\n';
    const DetectedLayout layout = detectKeyboardLayout();
    out << "Keyboard: " << layout.keyboard.layout << ' ' << layout.keyboard.variant << " (from "
        << layout.source << ")\n";
    out << "Programs found: " << installedPrograms().size() << '\n';
    const QStringList missing = missingRequirements();
    out << (missing.isEmpty() ? QStringLiteral("Ready.") : "Missing: " + missing.join(", "))
        << '\n';
    return missing.isEmpty() ? 0 : 1;
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && QByteArray(argv[1]) == "--check") {
        return check(argc, argv);
    }
    const QStringList missing = missingRequirements();
    if (!missing.isEmpty()) {
        qCritical("EasyTask cannot start. Missing: %s", qPrintable(missing.join(", ")));
        return 1;
    }
    QApplication application(argc, argv);
    QCoreApplication::setApplicationName("EasyTask");
    applyDarkTheme(application);
    const QString config =
        QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation) + "/session.json";
    MainWindow window(config, QStringLiteral("EasyTask isolated screen [%1]").arg(::getpid()));
    closeOnSignals(window);
    window.show();
    return QApplication::exec();
}
