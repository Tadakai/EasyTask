#include "core/macro_file.h"

#include <QtTest>

using namespace easytask;

class TestMacroFile : public QObject {
    Q_OBJECT

    QTemporaryDir directory_;

    QString write(const QByteArray& content) {
        const QString path = directory_.filePath("input.json");
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(content) != content.size()) {
            qFatal("cannot write the test file");
        }
        return path;
    }

private slots:
    void roundTripsEveryStepType() {
        Macro macro;
        macro.settings.program = "xev";
        macro.settings.repeats = 3;
        macro.steps = {RecordingStep{{{0.5, EventType::KeyPress, 38, 1, 2}}, 1.0}, ClickStep{},
                       AutoClickStep{}, WaitStep{2}, KeyStep{}};
        const QString path = directory_.filePath("sub/macro.json");
        QVERIFY(!saveMacro(path, macro));
        const LoadResult result = loadMacro(path);
        QVERIFY(result.macro.has_value());
        QCOMPARE(result.macro->settings.repeats, 3);
        QCOMPARE(result.macro->steps.size(), macro.steps.size());
        QCOMPARE(describe(result.macro->steps[0]), describe(macro.steps[0]));
    }

    void rejectsForeignFiles() {
        QVERIFY(!loadMacro(write("{broken")).macro);
        QVERIFY(!loadMacro(write(R"({"steps": []})")).macro);
        QVERIFY(!loadMacro(directory_.filePath("missing.json")).error.isEmpty());
    }

    void countsSkippedSteps() {
        const auto path = write(R"({"format": "easytask-macro", "version": 1,
            "steps": [{"type": "wait", "seconds": -1}, {"type": "wait", "seconds": 1}]})");
        const LoadResult result = loadMacro(path);
        QCOMPARE(result.skippedSteps, 1);
        QCOMPARE(result.macro->steps.size(), 1U);
    }
};

QTEST_GUILESS_MAIN(TestMacroFile)
#include "test_macro_file.moc"
