#ifndef CLIENTSESSION_H
#define CLIENTSESSION_H

#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>

class QThread;
class QTcpSocket;

// 一个客户端连接对应一个 ClientSession，它活在自己的工作线程里。
// 线程里只做三件事：读 socket、拆 JSON 包、把包写回 socket。
// 拆出来的消息用信号（队列连接）交回服务器所在的线程去处理，
// 别人要给它发数据时也只是排一个调用到它的线程，绝不跨线程直接写 socket。
class ClientSession : public QObject
{
    Q_OBJECT

public:
    explicit ClientSession(qintptr socketDescriptor);
    ~ClientSession() override;

    void start();                        // 起工作线程
    void stop();                         // 结束工作线程
    void post(const QByteArray &packet); // 任意线程可调：排队到本线程发送
    void postClose();                    // 任意线程可调：排队到本线程断开

    // 昵称只在服务器线程里读写（登录成功时写入，广播时读取），不需要加锁
    QString userName() const { return m_name; }
    void setUserName(const QString &name) { m_name = name; }

signals:
    void packetReceived(ClientSession *self, const QJsonObject &msg);
    void socketDisconnected(ClientSession *self);

private slots:
    void onThreadStarted();              // 以下槽都在工作线程里执行
    void onReadyRead();
    void onSocketDisconnected();
    void writePacket(const QByteArray &packet);
    void closeSocket();

private:
    qintptr m_descriptor;
    QThread *m_thread = nullptr;
    QTcpSocket *m_socket = nullptr;
    QByteArray m_buffer;
    QString m_name;
};

#endif // CLIENTSESSION_H
