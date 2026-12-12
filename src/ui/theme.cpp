#include "ui/theme.h"

#include <QApplication>
#include <QLabel>
#include <QPalette>
#include <QStyle>
#include <QStyleFactory>
#include <QWidget>

#include <array>
#include <utility>

namespace easytask {
namespace {

QPalette darkPalette() {
    const QColor window(0x12, 0x14, 0x1a);
    const QColor base(0x0f, 0x11, 0x16);
    const QColor button(0x25, 0x2a, 0x36);
    const QColor text(0xe6, 0xe8, 0xee);
    const QColor muted(0x6b, 0x72, 0x82);
    const QColor accent(0x3b, 0x82, 0xf6);
    QPalette palette(button, window);
    const std::array<std::pair<QPalette::ColorRole, QColor>, 12> colors{{
        {QPalette::Window, window},
        {QPalette::WindowText, text},
        {QPalette::Base, base},
        {QPalette::AlternateBase, QColor(0x15, 0x18, 0x20)},
        {QPalette::Text, text},
        {QPalette::Button, button},
        {QPalette::ButtonText, text},
        {QPalette::Highlight, accent},
        {QPalette::HighlightedText, Qt::white},
        {QPalette::ToolTipBase, button},
        {QPalette::ToolTipText, text},
        {QPalette::PlaceholderText, muted},
    }};
    for (const auto& [role, color] : colors) {
        palette.setColor(role, color);
    }
    for (const auto role : {QPalette::Text, QPalette::ButtonText, QPalette::WindowText}) {
        palette.setColor(QPalette::Disabled, role, muted);
    }
    return palette;
}

// Spin and combo boxes are left to Fusion: styling their frames would lose the arrows.
const char* const styleSheet = R"css(
QGroupBox {
    background: #1b1e27; border: 1px solid #2a2f3c; border-radius: 10px;
    margin-top: 26px; padding: 8px; font-weight: bold;
}
QGroupBox::title {
    subcontrol-origin: margin; left: 4px; top: 4px; color: #e6e8ee;
}
QGroupBox QWidget { font-weight: normal; }
QPushButton {
    background: #252a36; border: 1px solid #343a49; border-radius: 6px;
    padding: 6px 14px;
}
QPushButton:hover { background: #2e3444; border-color: #4a5266; }
QPushButton:pressed { background: #20242f; }
QPushButton:focus { border-color: #60a5fa; }
QPushButton:disabled { color: #6b7282; background: #1d2029; border-color: #282c37; }
QPushButton[role="primary"] {
    background: #2563eb; border-color: #3b82f6; color: white; font-weight: bold;
}
QPushButton[role="primary"]:hover { background: #3b82f6; }
QPushButton[role="stop"] {
    background: #b91c1c; border-color: #ef4444; color: white; font-weight: bold;
}
QPushButton[role="stop"]:hover { background: #dc2626; }
QPushButton[role="danger"] { color: #f87171; }
QPushButton[role="danger"]:disabled { color: #6b7282; }
QCheckBox::indicator {
    width: 14px; height: 14px; border: 1px solid #6b7282; border-radius: 4px;
    background: #0f1116;
}
QCheckBox::indicator:hover { border-color: #9aa3b5; }
QCheckBox::indicator:checked { background: #3b82f6; border-color: #93c5fd; }
QListWidget {
    border: 1px solid #2a2f3c; border-radius: 8px; padding: 4px; outline: none;
}
QListWidget::item { padding: 7px 6px; border-radius: 5px; }
QListWidget::item:selected { background: #2563eb; color: white; }
QLabel[role="hint"] { color: #9aa3b5; }
QLabel[role="clock"] { color: #9aa3b5; font-size: 22px; font-weight: bold; }
QLabel[role="clockRecording"] { color: #f87171; font-size: 22px; font-weight: bold; }
QLabel[role="clockPlaying"] { color: #60a5fa; font-size: 22px; font-weight: bold; }
QStatusBar { background: #1b1e27; border-top: 1px solid #2a2f3c; }
QStatusBar QLabel { padding: 4px 8px; }
QScrollArea { border: none; }
)css";

} // namespace

void applyDarkTheme(QApplication& application) {
    application.setStyle(QStyleFactory::create("Fusion"));
    application.setPalette(darkPalette());
    application.setStyleSheet(QString::fromLatin1(styleSheet));
}

QLabel* hintLabel(const QString& text) {
    auto* label = new QLabel(text);
    label->setWordWrap(true);
    label->setProperty("role", "hint");
    return label;
}

void setRole(QWidget* widget, const QString& role) {
    if (widget->property("role").toString() == role) {
        return;
    }
    widget->setProperty("role", role);
    widget->style()->unpolish(widget);
    widget->style()->polish(widget);
}

} // namespace easytask
