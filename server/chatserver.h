#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QFile>
#include <QHash>
#include <QJsonObject>
#include <QList>
#include <QSemaphore>
#include <QStringList>
#include <QTcpServer>

class ClientSession;

// 服务器：主线程里只做业务（登录校验、广播、用户列表维护），
// 收发字节的活交给每个连接自己的工作线程。
// 用户表只会在服务器这个线程里被改，所以真正共享的数据只有一条线程在动，
// 需要同步的地方只有「同时在线人数」这一个额度，用信号量来计数。
class ChatServer : public QTcpServer
{
    Q_OBJECT

public:
    explicit ChatServer(QObject *parent = nullptr);

    bool startServer(quint16 port);
    void setLogFile(const QString &path);   // 把日志同时写一份到文件，便于测试时统计
    void stopServer();
    QStringList onlineUsers() const;
    int connectionCount() const { return m_sessions.size(); }

signals:
    void logAdded(const QString &line);
    void onlineUsersChanged(const QStringList &users);
    void runningChanged(bool running);

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onPacketReceived(ClientSession *session, const QJsonObject &msg);
    void onSessionDisconnected(ClientSession *session);

private:
    void handleLogin(ClientSession *session, const QJsonObject &msg);
    void handleChat(ClientSession *session, const QJsonObject &msg);
    void handlePrivate(ClientSession *session, const QJsonObject &msg);
    void handleLogout(ClientSession *session);

    void broadcast(const QJsonObject &msg, ClientSession *except = nullptr);
    void broadcastUserList();
    QStringList sortedUsers() const;
    void log(const QString &text);

    QList<ClientSession *> m_sessions;              // 所有连接，含还没登录的
    QHash<QString, ClientSession *> m_users;        // 昵称 -> 会话，只在服务器线程访问
    QSemaphore m_slots;                             // 在线人数额度
    QFile *m_logFile = nullptr;
};

#endif // CHATSERVER_H
