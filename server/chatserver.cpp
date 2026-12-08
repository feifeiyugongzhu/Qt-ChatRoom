#include "chatserver.h"
#include "clientsession.h"
#include "protocol.h"

#include <QJsonArray>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
    , m_slots(Proto::MaxUserCount)
{
    // 队列连接里传 ClientSession* 需要先让元对象系统认识这个类型
    qRegisterMetaType<ClientSession *>("ClientSession*");
    qRegisterMetaType<QJsonObject>("QJsonObject");
}

bool ChatServer::startServer(quint16 port)
{
    if (isListening())
        return true;
    if (!listen(QHostAddress::Any, port)) {
        log(QStringLiteral("监听端口 %1 失败：%2").arg(port).arg(errorString()));
        return false;
    }
    log(QStringLiteral("服务器已在端口 %1 开始监听，等待客户端连接").arg(port));
    emit runningChanged(true);
    return true;
}

void ChatServer::setLogFile(const QString &path)
{
    delete m_logFile;
    m_logFile = new QFile(path);
    if (!m_logFile->open(QIODevice::WriteOnly | QIODevice::Text)) {
        delete m_logFile;
        m_logFile = nullptr;
        log(QStringLiteral("日志文件打开失败：%1").arg(path));
    }
}

void ChatServer::stopServer()
{
    if (!isListening())
        return;

    close();                                    // 先关监听，不再接受新连接
    log(QStringLiteral("服务器停止监听，正在断开所有客户端"));

    const QList<ClientSession *> sessions = m_sessions;
    const QByteArray bye = Proto::pack(Proto::systemMessage(QStringLiteral("服务器已关闭，连接即将断开")));
    for (ClientSession *session : sessions) {
        session->post(bye);
        session->postClose();
    }
    emit runningChanged(false);
}

QStringList ChatServer::onlineUsers() const
{
    return sortedUsers();
}

QStringList ChatServer::sortedUsers() const
{
    QStringList users = m_users.keys();
    users.sort();
    return users;
}

// 有新连接时 QTcpServer 会调这里（在主线程执行）。
// 注意这里没有用 nextPendingConnection()，而是直接拿描述符自己建 socket，
// 因为 QTcpSocket 一旦被使用过就不能再挪到别的线程，必须在新线程里创建。
void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    ClientSession *session = new ClientSession(socketDescriptor);
    connect(session, &ClientSession::packetReceived, this, &ChatServer::onPacketReceived);
    connect(session, &ClientSession::socketDisconnected, this, &ChatServer::onSessionDisconnected);

    m_sessions.append(session);
    session->start();

    log(QStringLiteral("新连接接入，等待登录（当前连接数 %1）").arg(m_sessions.size()));
}

void ChatServer::onPacketReceived(ClientSession *session, const QJsonObject &msg)
{
    const QString type = msg.value(QStringLiteral("type")).toString();

    if (type == Proto::Type::Login) {
        handleLogin(session, msg);
        return;
    }

    // 没登录的连接不允许发言
    if (session->userName().isEmpty()) {
        session->post(Proto::pack(Proto::systemMessage(QStringLiteral("请先登录"))));
        return;
    }

    if (type == Proto::Type::Chat)
        handleChat(session, msg);
    else if (type == Proto::Type::Private)
        handlePrivate(session, msg);
    else if (type == Proto::Type::Logout)
        handleLogout(session);
    else
        log(QStringLiteral("收到未知类型的消息：%1").arg(type));
}

void ChatServer::handleLogin(ClientSession *session, const QJsonObject &msg)
{
    const QString name = msg.value(QStringLiteral("name")).toString().trimmed();

    if (name.isEmpty()) {
        session->post(Proto::pack(Proto::loginResult(false, QStringLiteral("昵称不能为空"))));
        return;
    }
    if (m_users.contains(name)) {
        session->post(Proto::pack(Proto::loginResult(false, QStringLiteral("昵称 %1 已被占用").arg(name))));
        log(QStringLiteral("%1 登录被拒绝：昵称重复").arg(name));
        return;
    }
    if (!m_slots.tryAcquire()) {
        session->post(Proto::pack(Proto::loginResult(false, QStringLiteral("服务器在线人数已满"))));
        log(QStringLiteral("%1 登录被拒绝：在线人数已满").arg(name));
        return;
    }

    session->setUserName(name);
    m_users.insert(name, session);
    log(QStringLiteral("%1 登录成功，当前在线 %2 人").arg(name).arg(m_users.size()));

    session->post(Proto::pack(Proto::loginResult(true, QStringLiteral("登录成功"))));
    broadcastUserList();                                              // 先同步用户列表
    broadcast(Proto::systemMessage(QStringLiteral("%1 进入聊天室").arg(name)));
    emit onlineUsersChanged(sortedUsers());
}

void ChatServer::handleChat(ClientSession *session, const QJsonObject &msg)
{
    const QString text = msg.value(QStringLiteral("text")).toString();
    if (text.isEmpty())
        return;

    const QString from = session->userName();
    log(QStringLiteral("广播 %1 的消息：%2").arg(from, text));
    broadcast(Proto::chatMessage(from, text));   // 群发，发送者自己也会收到一份
}

void ChatServer::handlePrivate(ClientSession *session, const QJsonObject &msg)
{
    const QString to = msg.value(QStringLiteral("to")).toString();
    const QString text = msg.value(QStringLiteral("text")).toString();
    const QString from = session->userName();

    ClientSession *target = m_users.value(to);
    if (!target || to == from) {
        session->post(Proto::pack(Proto::systemMessage(
            QStringLiteral("私聊失败：%1 不在线").arg(to))));
        return;
    }

    // 服务器中转：发给对方一份，再回显给发送者一份
    const QByteArray packet = Proto::pack(Proto::privateMessage(from, to, text));
    target->post(packet);
    session->post(packet);
    log(QStringLiteral("中转私聊：%1 -> %2：%3").arg(from, to, text));
}

void ChatServer::handleLogout(ClientSession *session)
{
    log(QStringLiteral("%1 主动退出").arg(session->userName()));
    session->post(Proto::pack(Proto::systemMessage(QStringLiteral("已退出聊天室"))));
    session->postClose();
}

// 一个连接断开：清理用户表、归还额度、通知其他人
void ChatServer::onSessionDisconnected(ClientSession *session)
{
    const QString name = session->userName();

    if (!name.isEmpty() && m_users.value(name) == session) {
        m_users.remove(name);
        m_slots.release();                          // 归还一个在线名额
        log(QStringLiteral("%1 断开连接，当前在线 %2 人").arg(name).arg(m_users.size()));

        broadcastUserList();                        // 先刷新剩余成员的用户列表
        broadcast(Proto::systemMessage(QStringLiteral("%1 离开聊天室").arg(name)));
        emit onlineUsersChanged(sortedUsers());
    } else {
        log(QStringLiteral("一个尚未登录的连接已断开"));
    }

    m_sessions.removeAll(session);
    session->stop();                                // 结束它的工作线程，对象随后自动析构
}

void ChatServer::broadcast(const QJsonObject &msg, ClientSession *except)
{
    const QByteArray packet = Proto::pack(msg);
    for (ClientSession *session : m_sessions) {
        if (session == except || session->userName().isEmpty())
            continue;                               // 没登录的还没资格收消息
        session->post(packet);                      // 排到各自的线程去写，不会卡住这里
    }
}

void ChatServer::broadcastUserList()
{
    const QJsonObject msg = Proto::userListMessage(sortedUsers());
    broadcast(msg);
}

void ChatServer::log(const QString &text)
{
    const QString line = QStringLiteral("[%1] %2").arg(Proto::currentTime(), text);
    emit logAdded(line);
    if (m_logFile) {
        m_logFile->write(line.toUtf8() + '\n');
        m_logFile->flush();
    }
}
