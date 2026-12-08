#ifndef UITHEME_H
#define UITHEME_H

// 固定使用 Fusion 风格的浅色配色：不管系统是不是深色模式，
// 服务器和客户端看起来都一样，截图和演示的时候比较整齐

#include <QApplication>
#include <QColor>
#include <QFont>
#include <QPalette>

inline void applyLightTheme(QApplication &app)
{
    app.setStyle(QStringLiteral("Fusion"));

    QPalette palette;
    palette.setColor(QPalette::Window, QColor(0xF4, 0xF5, 0xF7));
    palette.setColor(QPalette::WindowText, QColor(0x22, 0x22, 0x22));
    palette.setColor(QPalette::Base, Qt::white);
    palette.setColor(QPalette::AlternateBase, QColor(0xF0, 0xF2, 0xF5));
    palette.setColor(QPalette::Text, QColor(0x22, 0x22, 0x22));
    palette.setColor(QPalette::Button, QColor(0xE8, 0xEB, 0xEF));
    palette.setColor(QPalette::ButtonText, QColor(0x22, 0x22, 0x22));
    palette.setColor(QPalette::BrightText, Qt::red);
    palette.setColor(QPalette::Highlight, QColor(0x3C, 0x7D, 0xD9));
    palette.setColor(QPalette::HighlightedText, Qt::white);
    palette.setColor(QPalette::ToolTipBase, Qt::white);
    palette.setColor(QPalette::ToolTipText, QColor(0x22, 0x22, 0x22));
    palette.setColor(QPalette::PlaceholderText, QColor(0x9A, 0xA0, 0xA6));
    app.setPalette(palette);

    QFont font(QStringLiteral("Microsoft YaHei"), 10);
    app.setFont(font);
}

#endif // UITHEME_H
