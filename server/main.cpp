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
    parser.addOption(portOption);
    parser.addOption(autoOption);
    parser.addOption(logOption);
    parser.addOption(shotOption);
    parser.addOption(shotAtOption);
    parser.process(app);

    const quint16 port = static_cast<quint16>(parser.value(portOption).toUShort());
    const QString shotPath = parser.value(shotOption);
    const int shotAt = parser.value(shotAtOption).toInt();

    ServerWindow window;
    if (parser.isSet(logOption))
        window.enableLogFile(parser.value(logOption));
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

    return app.exec();
}
