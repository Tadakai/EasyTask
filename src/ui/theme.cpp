#include "ui/theme.h"

#include <QApplication>
#include <QPalette>
#include <QStyleFactory>

namespace easytask {

void applyDarkTheme(QApplication& application) {
    const QColor window(0x1b, 0x1e, 0x27);
    const QColor text(0xe6, 0xe8, 0xee);
    // Fusion derives the remaining shades from the button and window colors.
    QPalette palette(QColor(0x2a, 0x2f, 0x3c), window);
    for (const auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) {
        palette.setColor(role, text);
        palette.setColor(QPalette::Disabled, role, QColor(0x6b, 0x72, 0x82));
    }
    palette.setColor(QPalette::Base, QColor(0x12, 0x14, 0x1a));
    palette.setColor(QPalette::Highlight, QColor(0x3b, 0x82, 0xf6));
    application.setStyle(QStyleFactory::create("Fusion"));
    application.setPalette(palette);
}

} // namespace easytask
