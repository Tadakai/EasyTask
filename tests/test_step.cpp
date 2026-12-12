#include "core/step.h"

#include <QtTest>

using namespace easytask;

namespace {

std::vector<Action> expand(const Step& step) {
    std::vector<Action> actions;
    forEachAction(
        step, [](const QString&) { return 65; },
        [&](const Action& action) {
            actions.push_back(action);
            return true;
        });
    return actions;
}

long presses(const std::vector<Action>& actions) {
    return std::count_if(actions.begin(), actions.end(), [](const Action& action) {
        return action.type == EventType::ButtonPress;
    });
}

double totalDelay(const std::vector<Action>& actions) {
    double total = 0;
    for (const auto& action : actions) {
        total += action.delay;
    }
    return total;
}

} // namespace

class TestStep : public QObject {
    Q_OBJECT

private slots:
    void autoClickRespectsClickCount() {
        const AutoClickStep step{MouseButton::Right, 1, 2, 10, RepeatMode::Clicks, 4};
        QCOMPARE(presses(expand(step)), 4);
    }

    void autoClickConvertsSecondsToClicks() {
        const AutoClickStep step{MouseButton::Left, 1, 2, 100, RepeatMode::Seconds, 2};
        QCOMPARE(presses(expand(step)), 20);
    }

    void endlessAutoClickStopsWhenConsumerRefuses() {
        const AutoClickStep step{MouseButton::Left, 1, 2, 10, RepeatMode::UntilStopped, 0};
        int seen = 0;
        const bool finished = forEachAction(
            step, [](const QString&) { return 0; }, [&](const Action&) { return ++seen < 50; });
        QVERIFY(!finished);
        QCOMPARE(seen, 50);
    }

    void recordingKeepsItsDuration() {
        const RecordingStep step{{{1.0, EventType::Motion, 0, 3, 4}}, 3.0};
        QCOMPARE(totalDelay(expand(step)), 3.0);
    }

    void keyStepPressesAndReleases() {
        const auto actions = expand(KeyStep{QStringLiteral("a"), 2});
        QCOMPARE(actions.size(), 4U);
        QCOMPARE(actions.front().detail, 65);
    }

    void rejectsInvalidValues() {
        QVERIFY(validate(WaitStep{-1}).has_value());
        QVERIFY(validate(AutoClickStep{MouseButton::Left, 0, 0, 5}).has_value());
        QVERIFY(validate(KeyStep{QString(), 1}).has_value());
        QVERIFY(!validate(ClickStep{}).has_value());
    }

    void describesSteps() {
        QCOMPARE(describe(ClickStep{MouseButton::Left, 5, 6, 2}),
                 QStringLiteral("Click left button at (5, 6), 2x"));
    }
};

QTEST_GUILESS_MAIN(TestStep)
#include "test_step.moc"
