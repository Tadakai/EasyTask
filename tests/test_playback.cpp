#include "core/playback.h"
#include "core/stopwatch.h"

#include <QtTest>

#include <thread>

using namespace easytask;

namespace {

class FakeSink : public PlaybackSink {
public:
    void send(const Action& action) override { sent.push_back(action); }
    int keyCode(const QString&) override { return 38; }
    void stepStarted(std::size_t, int round) override { rounds = round; }

    long count(EventType type) const {
        return std::count_if(sent.begin(), sent.end(),
                             [&](const Action& action) { return action.type == type; });
    }

    std::vector<Action> sent;
    int rounds = 0;
};

} // namespace

class TestPlayback : public QObject {
    Q_OBJECT

private slots:
    void repeatsTheRequestedNumberOfRounds() {
        FakeSink sink;
        const std::vector<Step> steps{KeyStep{QStringLiteral("a"), 1}};
        runPlayback(steps, {3, 0}, std::stop_token(), sink);
        QCOMPARE(sink.rounds, 3);
        QCOMPARE(sink.count(EventType::KeyPress), 3);
    }

    void releasesHeldButtons() {
        FakeSink sink;
        const RecordingStep step{{{0, EventType::ButtonPress, 1, 2, 3}}, 0};
        runPlayback({step}, {1, 0}, std::stop_token(), sink);
        QCOMPARE(sink.count(EventType::ButtonRelease), 1);
    }

    void stopsAnEndlessRunPromptly() {
        FakeSink sink;
        const std::vector<Step> steps{WaitStep{60}};
        QElapsedTimer timer;
        timer.start();
        std::jthread worker(
            [&](const std::stop_token& stop) { runPlayback(steps, {0, 1}, stop, sink); });
        QTest::qWait(50);
        worker.request_stop();
        worker.join();
        QVERIFY(timer.elapsed() < 5000);
    }

    void stopwatchKeepsTheLastTotal() {
        Stopwatch::Clock::time_point now{};
        Stopwatch watch([&] { return now; });
        watch.start();
        now += std::chrono::milliseconds(3665500);
        QCOMPARE(formatDuration(watch.stop()), QStringLiteral("01:01:05.5"));
        now += std::chrono::seconds(100);
        QCOMPARE(formatDuration(watch.elapsed()), QStringLiteral("01:01:05.5"));
    }
};

QTEST_GUILESS_MAIN(TestPlayback)
#include "test_playback.moc"
