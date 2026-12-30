#include "system/environment.h"
#include "system/program_catalog.h"

#include <QtTest>

using namespace easytask;

class TestPrograms : public QObject {
    Q_OBJECT

private slots:
    void parsesAnEntry() {
        const QString entry = "[Desktop Entry]\nType=Application\nName=Game\n"
                              "Name[pt_BR]=Jogo\nExec=game --size=50%% %U\n"
                              "StartupWMClass=GameClass\n[Desktop Action x]\nName=Other\n";
        const auto program = parseDesktopEntry(entry, "org.game", "pt_BR");
        QVERIFY(program.has_value());
        QCOMPARE(program->name, QStringLiteral("Jogo"));
        QCOMPARE(program->command, QStringLiteral("game --size=50%"));
        QCOMPARE(program->ids, QStringList({"org.game", "gameclass"}));
    }

    void skipsHiddenEntries() {
        const QString entry = "[Desktop Entry]\nName=A\nExec=a\nNoDisplay=true\n";
        QVERIFY(!parseDesktopEntry(entry, "a", "en_US"));
    }

    void identifiesExecutables() {
        QCOMPARE(executableName("env A=1 /usr/bin/gimp"), QStringLiteral("gimp"));
        QVERIFY(executableName("steam steam://rungameid/1").isEmpty());
        QVERIFY(executableName("flatpak run org.example.App").isEmpty());
    }

    void isolatesChildPrograms() {
        QProcessEnvironment base;
        base.insert("WAYLAND_DISPLAY", "wayland-1");
        base.insert("SWAYSOCK", "socket");
        QCOMPARE(desktopName(base), QStringLiteral("sway"));
        const auto child = isolatedEnvironment(":7", base);
        QVERIFY(child.value("WAYLAND_DISPLAY") != "wayland-1");
        QVERIFY(!child.contains("SWAYSOCK"));
        QCOMPARE(child.value("DISPLAY"), QStringLiteral(":7"));
    }

    void detectsARunningProcess() {
        QProcess sleeper;
        sleeper.start("sleep", {"30"});
        QVERIFY(sleeper.waitForStarted());
        const QList<Program> programs{{"Sleeper", "sleep 30", {}, {"sleeper"}}};
        QTRY_COMPARE(runningPrograms(programs), QStringList{"Sleeper"});
        sleeper.kill();
        sleeper.waitForFinished();
    }
};

QTEST_GUILESS_MAIN(TestPrograms)
#include "test_programs.moc"
