#include "clientwindow.h"
#include "protocol.h"
#include "screenshot.h"
#include "uitheme.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

#include <cstdio>

// 客户端入口。
// 手动点按钮走的是同一条路，下面的命令行只是让自动化测试能跑脚本，
// 也就是实验里说的“辅助调试功能”。
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    applyLightTheme(app);
    QApplication::setApplicationName(QStringLiteral("ChatClient"));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption nameOption(QStringLiteral("name"), QStringLiteral("昵称"),
                                        QStringLiteral("name"));
    const QCommandLineOption hostOption(QStringLiteral("server"), QStringLiteral("服务器地址"),
                                        QStringLiteral("host"), QStringLiteral("127.0.0.1"));
    const QCommandLineOption portOption(QStringLiteral("port"), QStringLiteral("服务器端口"),
                                        QStringLiteral("port"),
                                        QString::number(Proto::DefaultPort));
    const QCommandLineOption autoOption(QStringLiteral("auto"), QStringLiteral("启动后自动连接"));
    const QCommandLineOption sendOption(QStringLiteral("send-at"),
                                        QStringLiteral("定时发群消息 毫秒:内容（可重复）"),
                                        QStringLiteral("spec"));
    const QCommandLineOption privateOption(QStringLiteral("private-at"),
                                          QStringLiteral("定时发私聊 毫秒:对象:内容（可重复）"),
                                          QStringLiteral("spec"));
    const QCommandLineOption targetOption(QStringLiteral("private-to"),
                                          QStringLiteral("把某个用户设为私聊对象"),
                                          QStringLiteral("name"));
    const QCommandLineOption shotOption(QStringLiteral("shot"), QStringLiteral("截图保存路径"),
                                        QStringLiteral("file"));
    const QCommandLineOption shotAtOption(QStringLiteral("shot-at"),
                                          QStringLiteral("截图时刻，毫秒"),
                                          QStringLiteral("ms"), QStringLiteral("0"));
    const QCommandLineOption quitOption(QStringLiteral("quit-at"),
                                        QStringLiteral("定时退出，毫秒"), QStringLiteral("ms"),
                                        QStringLiteral("0"));
    parser.addOption(nameOption);
    parser.addOption(hostOption);
    parser.addOption(portOption);
    parser.addOption(autoOption);
    parser.addOption(sendOption);
    parser.addOption(privateOption);
    parser.addOption(targetOption);
    parser.addOption(shotOption);
    parser.addOption(shotAtOption);
    parser.addOption(quitOption);
    parser.process(app);

    const QString name = parser.value(nameOption);
    const QString host = parser.value(hostOption);
    const quint16 port = static_cast<quint16>(parser.value(portOption).toUShort());
    const QString shotPath = parser.value(shotOption);
    const int shotAt = parser.value(shotAtOption).toInt();
    const int quitAt = parser.value(quitOption).toInt();

    ClientWindow window;
    if (!name.isEmpty())
        window.setLoginFields(name, host, port);
    window.show();

    if (parser.isSet(autoOption)) {
        QTimer::singleShot(300, &window, [&window] { window.connectNow(); });
    }

    if (parser.isSet(targetOption)) {
        const QString target = parser.value(targetOption);
        QTimer::singleShot(1500, &window, [&window, target] { window.setPrivateTarget(target); });
    }

    for (const QString &spec : parser.values(sendOption)) {
        const int sep = spec.indexOf(QLatin1Char(':'));
        if (sep <= 0)
            continue;
        const int delay = spec.left(sep).toInt();
        const QString text = spec.mid(sep + 1);
        QTimer::singleShot(delay, &window, [&window, text] { window.sendText(text); });
    }

    for (const QString &spec : parser.values(privateOption)) {
        const int first = spec.indexOf(QLatin1Char(':'));
        const int second = spec.indexOf(QLatin1Char(':'), first + 1);
        if (first <= 0 || second <= first)
            continue;
        const int delay = spec.left(first).toInt();
        const QString target = spec.mid(first + 1, second - first - 1);
        const QString text = spec.mid(second + 1);
        QTimer::singleShot(delay, &window, [&window, target, text] {
            window.setPrivateTarget(target);
            window.sendText(text);
        });
    }

    if (!shotPath.isEmpty()) {
        QTimer::singleShot(qMax(shotAt, 500), &window, [&window, &shotPath, &app, quitAt] {
            const bool ok = saveWidgetShot(&window, shotPath);
            std::fprintf(stderr, "截图%s：%s\n", ok ? "成功" : "失败", qPrintable(shotPath));
            if (quitAt <= 0)
                app.quit();          // 指定了 quit-at 就继续在线，让服务器那边还能统计到
        });
    }

    if (quitAt > 0) {
        QTimer::singleShot(quitAt, &window, [&window, &app] {
            window.disconnectNow();
            QTimer::singleShot(400, &app, &QCoreApplication::quit);
        });
    }

    return app.exec();
}
