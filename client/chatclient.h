#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QAbstractSocket>
#include <QByteArray>
#include <QJsonObject>
#include <QObject>
#include <QString>
#include <QStringList>

class QTcpSocket;

// 客户端：只有一个 socket，全程留在界面线程里。
// QTcpSocket 本身是异步的（不阻塞），所以界面不会卡；
// 真正会阻塞的活（比如大文件收发）才需要另开线程，聊天室用不上。
class ChatClient : public QObject
{
    Q_OBJECT

public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QString &host, quint16 port, const QString &name);
    void disconnectFromServer();
    void sendChat(const QString &text);
    void sendPrivate(const QString &to, const QString &text);

    bool isConnected() const;
    QString userName() const { return m_name; }

signals:
    void connected();
    void closed(const QString &reason);
    void loginResult(bool ok, const QString &text);
    void userListChanged(const QStringList &users);
    void chatArrived(const QString &from, const QString &text, const QString &time);
    void privateArrived(const QString &from, const QString &to, const QString &text,
                        bool outgoing, const QString &time);
    void systemArrived(const QString &text, const QString &time);

private slots:
    void onConnected();
    void onReadyRead();
    void onDisconnected();
    void onSocketError(QAbstractSocket::SocketError error);

private:
    void handlePacket(const QJsonObject &msg);

    QTcpSocket *m_socket;
    QByteArray m_buffer;
    QString m_name;
};

#endif // CHATCLIENT_H
