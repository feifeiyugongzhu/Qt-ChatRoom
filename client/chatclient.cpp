#include "chatclient.h"
#include "protocol.h"

#include <QJsonArray>
#include <QTcpSocket>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::errorOccurred, this, &ChatClient::onSocketError);
}

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &name)
{
    m_name = name.trimmed();
    m_buffer.clear();
    m_socket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        QJsonObject bye;
        bye.insert(QStringLiteral("type"), Proto::Type::Logout);
        m_socket->write(Proto::pack(bye));
        m_socket->disconnectFromHost();      // 等数据写完再真正关闭
    }
}

bool ChatClient::isConnected() const
{
    return m_socket->state() == QAbstractSocket::ConnectedState;
}

void ChatClient::sendChat(const QString &text)
{
    if (!isConnected() || text.isEmpty())
        return;
    m_socket->write(Proto::pack(Proto::chatMessage(m_name, text)));
}

void ChatClient::sendPrivate(const QString &to, const QString &text)
{
    if (!isConnected() || text.isEmpty() || to.isEmpty())
        return;
    m_socket->write(Proto::pack(Proto::privateMessage(m_name, to, text)));
}

void ChatClient::onConnected()
{
    // 连上之后第一件事是报上昵称，服务器校验通过才算真正进入聊天室
    m_socket->write(Proto::pack(Proto::loginMessage(m_name)));
    emit connected();
}

void ChatClient::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    QJsonObject msg;
    while (Proto::take(m_buffer, msg))
        handlePacket(msg);
}

void ChatClient::handlePacket(const QJsonObject &msg)
{
    const QString type = msg.value(QStringLiteral("type")).toString();

    if (type == Proto::Type::LoginOk) {
        emit loginResult(true, msg.value(QStringLiteral("text")).toString());
    } else if (type == Proto::Type::LoginFail) {
        emit loginResult(false, msg.value(QStringLiteral("text")).toString());
    } else if (type == Proto::Type::UserList) {
        QStringList users;
        const QJsonArray array = msg.value(QStringLiteral("users")).toArray();
        for (const auto &item : array)
            users.append(item.toString());
        emit userListChanged(users);
    } else if (type == Proto::Type::Chat) {
        emit chatArrived(msg.value(QStringLiteral("from")).toString(),
                         msg.value(QStringLiteral("text")).toString(),
                         msg.value(QStringLiteral("time")).toString());
    } else if (type == Proto::Type::Private) {
        const QString from = msg.value(QStringLiteral("from")).toString();
        emit privateArrived(from,
                            msg.value(QStringLiteral("to")).toString(),
                            msg.value(QStringLiteral("text")).toString(),
                            from == m_name,
                            msg.value(QStringLiteral("time")).toString());
    } else if (type == Proto::Type::System) {
        emit systemArrived(msg.value(QStringLiteral("text")).toString(),
                           msg.value(QStringLiteral("time")).toString());
    }
}

void ChatClient::onDisconnected()
{
    emit closed(QStringLiteral("与服务器的连接已断开"));
}

void ChatClient::onSocketError(QAbstractSocket::SocketError error)
{
    if (error == QAbstractSocket::RemoteHostClosedError)
        return;                     // 这种情况 disconnected() 会再报一次，避免重复提示
    emit closed(QStringLiteral("连接出错：%1").arg(m_socket->errorString()));
}
