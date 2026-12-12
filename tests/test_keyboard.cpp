#include "system/environment.h"
#include "system/keyboard_parsers.h"

#include <QtTest>

using namespace easytask;

namespace {

const XkbNames names = parseXkbRules("! layout\n  br  Portuguese (Brazil)\n"
                                     "! variant\n  intl  us: English (intl.)\n");

QString text(const std::optional<KeyboardLayout>& found) {
    return found ? found->layout + "/" + found->variant : QStringLiteral("none");
}

} // namespace

class TestKeyboard : public QObject {
    Q_OBJECT

private slots:
    void readsXkbDescriptions() {
        QCOMPARE(names.value("Portuguese (Brazil)").layout, QStringLiteral("br"));
        QCOMPARE(names.value("English (intl.)").variant, QStringLiteral("intl"));
    }

    void readsEachCompositor() {
        const QString hyprland = R"json({"keyboards": [{"main": true, "layout": "us,br",
            "variant": ",abnt2", "active_layout_index": 1}]})json";
        const QString sway = R"json([{"type": "keyboard", "xkb_active_layout_index": 0,
            "xkb_layout_names": ["Portuguese (Brazil)"]}])json";
        const QString niri = R"json({"names": ["Portuguese (Brazil)"], "current_idx": 0})json";
        QCOMPARE(text(parseHyprland(hyprland, names)), QStringLiteral("br/abnt2"));
        QCOMPARE(text(parseSway(sway, names)), QStringLiteral("br/"));
        QCOMPARE(text(parseNiri(niri, names)), QStringLiteral("br/"));
        QCOMPARE(text(parseGnome("[('xkb', 'us+intl')]")), QStringLiteral("us/intl"));
        QCOMPARE(text(parseKde("LayoutList=us,br\nVariantList=,abnt2\n", 1)),
                 QStringLiteral("br/abnt2"));
    }

    void readsGenericSources() {
        const QString localectl = "  X11 Layout: br\n  X11 Variant: abnt2\n";
        QCOMPARE(text(parseLabeled(localectl, "X11 Layout", "X11 Variant")),
                 QStringLiteral("br/abnt2"));
    }

    void ignoresUnusableAnswers() {
        QCOMPARE(text(parseHyprland("garbage", names)), QStringLiteral("none"));
        QCOMPARE(text(parseNiri("{}", names)), QStringLiteral("none"));
        QCOMPARE(text(pickLayout("", "", 0)), QStringLiteral("none"));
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
};

QTEST_GUILESS_MAIN(TestKeyboard)
#include "test_keyboard.moc"
