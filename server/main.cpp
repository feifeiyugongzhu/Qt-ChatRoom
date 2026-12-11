#include "protocol.h"
#include "screenshot.h"
#include "uitheme.h"
#include "serverwindow.h"

#include <QApplication>
#include <QCommandLineParser>
#include <QTimer>

#include <cstdio>

// 服务器入口。
// 正常打开：窗口里点“启动监听”即可。
// 自动模式（方便脚本测试）：--port 8888 --auto --shot 路径 --shot-at 毫秒
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    applyLightTheme(app);
    QApplication::setApplicationName(QStringLiteral("ChatServer"));

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption portOption(QStringLiteral("port"),
                                        QStringLiteral("监听端口，默认 %1").arg(Proto::DefaultPort),
                                        QStringLiteral("port"));
    const QCommandLineOption autoOption(QStringLiteral("auto"),
                                        QStringLiteral("启动后立即开始监听（脚本测试用）"));
    const QCommandLineOption shotOption(QStringLiteral("shot"),
                                        QStringLiteral("截图保存路径"), QStringLiteral("file"));
    const QCommandLineOption logOption(QStringLiteral("log"),
                                       QStringLiteral("把服务器日志另存为文件"), QStringLiteral("file"));
    const QCommandLineOption shotAtOption(QStringLiteral("shot-at"),
                                          QStringLiteral("截图时刻，毫秒"), QStringLiteral("ms"),
                                          QStringLiteral("0"));
    const QCommandLineOption quitAtOption(QStringLiteral("quit-at"),
                                          QStringLiteral("定时退出，毫秒（录制演示用）"), QStringLiteral("ms"),
                                          QStringLiteral("0"));
    const QCommandLineOption stopAtOption(QStringLiteral("stop-at"),
                                          QStringLiteral("定时停止监听，窗口保留（录制演示用）"),
                                          QStringLiteral("ms"), QStringLiteral("0"));
    const QCommandLineOption posOption(QStringLiteral("pos"),
                                       QStringLiteral("窗口位置 x,y（录制演示用）"),
                                       QStringLiteral("x,y"));
    const QCommandLineOption sizeOption(QStringLiteral("size"),
                                        QStringLiteral("窗口尺寸 宽x高（录制演示用）"),
                                        QStringLiteral("w,h"));
    parser.addOption(portOption);
    parser.addOption(autoOption);
    parser.addOption(logOption);
    parser.addOption(shotOption);
    parser.addOption(shotAtOption);
    parser.addOption(quitAtOption);
    parser.addOption(stopAtOption);
    parser.addOption(posOption);
    parser.addOption(sizeOption);
    parser.process(app);

    const quint16 port = static_cast<quint16>(parser.value(portOption).toUShort());
    const QString shotPath = parser.value(shotOption);
    const int shotAt = parser.value(shotAtOption).toInt();
    const int quitAt = parser.value(quitAtOption).toInt();
    const int stopAt = parser.value(stopAtOption).toInt();

    ServerWindow window;
    if (parser.isSet(logOption))
        window.enableLogFile(parser.value(logOption));

    // 录制演示时把四个窗口摆成两行两列，位置和尺寸都从命令行给，免得手拖
    if (parser.isSet(sizeOption)) {
        const QStringList parts = parser.value(sizeOption).split(QLatin1Char('x'));
        if (parts.size() == 2)
            window.resize(parts.at(0).toInt(), parts.at(1).toInt());
    }
    if (parser.isSet(posOption)) {
        const QStringList parts = parser.value(posOption).split(QLatin1Char(','));
        if (parts.size() == 2)
            window.move(parts.at(0).toInt(), parts.at(1).toInt());
    }

    window.show();

    if (parser.isSet(autoOption)) {
        const quint16 listenPort = port > 0 ? port : Proto::DefaultPort;
        QTimer::singleShot(200, &window, [&window, listenPort] {
            window.startListening(listenPort);
        });
    }

    if (!shotPath.isEmpty()) {
        QTimer::singleShot(qMax(shotAt, 500), &window, [&window, &shotPath, &app] {
            const bool ok = saveWidgetShot(&window, shotPath);
            std::fprintf(stderr, "截图%s：%s\n", ok ? "成功" : "失败", qPrintable(shotPath));
            app.quit();
        });
    }

    if (stopAt > 0) {                    // 只停监听，窗口留着显示“未监听”
        QTimer::singleShot(stopAt, &window, [&window] { window.stopListening(); });
    }

    if (quitAt > 0) {
        QTimer::singleShot(quitAt, &window, [&window, &app] {
            window.stopListening();              // 先礼后兵：给客户端发一条告别消息
            QTimer::singleShot(600, &app, &QCoreApplication::quit);
        });
    }

    return app.exec();
}
