#ifndef SCREENSHOT_H
#define SCREENSHOT_H

// 调试小工具：把当前窗口画到一张 PNG 上，方便自动化测试时留证据
// （命令行加 --shot 路径 --shot-at 毫秒 即可，正常手动运行不会触发）

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QPixmap>
#include <QWidget>

inline bool saveWidgetShot(QWidget *widget, const QString &path)
{
    if (!widget || path.isEmpty())
        return false;

    QDir().mkpath(QFileInfo(path).absolutePath());

    QPixmap pixmap(widget->size());
    pixmap.fill(Qt::white);
    widget->render(&pixmap);
    return pixmap.save(path, "PNG");
}

#endif // SCREENSHOT_H
