#ifndef PROTOCOL_H
#define PROTOCOL_H

// 服务器与客户端共用的聊天室协议（头文件，两个子工程一起 include）
//
// 一条消息的格式：4 字节大端长度前缀 + 一段紧凑 JSON。
// TCP 是字节流，一次 readyRead 可能只收到半条消息，也可能一次收到好几条，
// 所以必须用长度前缀自己分帧，读的时候先攒在缓冲区里，凑够一条再解析。

#include <QByteArray>
#include <QDataStream>
#include <QDateTime>
#include <QIODevice>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QString>
#include <QStringList>

namespace Proto {

inline const quint16 DefaultPort = 8888;
inline const int MaxUserCount = 32;        // 同时在线人数上限（服务器用信号量控制）
inline const quint32 MaxBodySize = 64 * 1024;

// 消息类型，统一放在 JSON 的 "type" 字段里
namespace Type {
inline const QString Login     = QStringLiteral("login");
inline const QString LoginOk   = QStringLiteral("login_ok");
inline const QString LoginFail = QStringLiteral("login_fail");
inline const QString Chat      = QStringLiteral("chat");
inline const QString Private   = QStringLiteral("private");
inline const QString UserList  = QStringLiteral("userlist");
inline const QString System    = QStringLiteral("system");
inline const QString Logout    = QStringLiteral("logout");
}

inline QString currentTime()
{
    return QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss"));
}

// 把 JSON 打成一个带长度前缀的包
inline QByteArray pack(const QJsonObject &obj)
{
    const QByteArray body = QJsonDocument(obj).toJson(QJsonDocument::Compact);
    QByteArray packet;
    {
        QDataStream out(&packet, QIODevice::WriteOnly);
        out.setByteOrder(QDataStream::BigEndian);
        out << quint32(body.size());
    }
    packet.append(body);
    return packet;
}

// 从接收缓冲区里取出一个完整的消息；数据不够一条时返回 false，缓冲区内容不动
inline bool take(QByteArray &buffer, QJsonObject &msg)
{
    if (buffer.size() < 4)
        return false;

    quint32 length = 0;
    {
        QByteArray head = buffer.left(4);
        QDataStream in(&head, QIODevice::ReadOnly);
        in.setByteOrder(QDataStream::BigEndian);
        in >> length;
    }

    // 长度明显不合理，说明数据流已经错位，丢掉缓冲区避免死循环
    if (length == 0 || length > MaxBodySize) {
        buffer.clear();
        return false;
    }

    if (buffer.size() < qint64(4 + length))
        return false;                       // 还没收全，等下一批数据

    const QByteArray body = buffer.mid(4, int(length));
    buffer.remove(0, int(4 + length));

    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(body, &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject())
        return false;
    msg = doc.object();
    return true;
}

/* ---------- 下面几个函数只是拼消息，省得每处都写一遍字段名 ---------- */

inline QJsonObject loginMessage(const QString &name)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), Type::Login);
    o.insert(QStringLiteral("name"), name);
    return o;
}

inline QJsonObject loginResult(bool ok, const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), ok ? Type::LoginOk : Type::LoginFail);
    o.insert(QStringLiteral("text"), text);
    return o;
}

inline QJsonObject chatMessage(const QString &from, const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), Type::Chat);
    o.insert(QStringLiteral("from"), from);
    o.insert(QStringLiteral("text"), text);
    o.insert(QStringLiteral("time"), currentTime());
    return o;
}

inline QJsonObject privateMessage(const QString &from, const QString &to, const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), Type::Private);
    o.insert(QStringLiteral("from"), from);
    o.insert(QStringLiteral("to"), to);
    o.insert(QStringLiteral("text"), text);
    o.insert(QStringLiteral("time"), currentTime());
    return o;
}

inline QJsonObject systemMessage(const QString &text)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), Type::System);
    o.insert(QStringLiteral("text"), text);
    o.insert(QStringLiteral("time"), currentTime());
    return o;
}

inline QJsonObject userListMessage(const QStringList &users)
{
    QJsonObject o;
    o.insert(QStringLiteral("type"), Type::UserList);
    o.insert(QStringLiteral("count"), users.size());
    QJsonArray array;
    for (const QString &name : users)
        array.append(name);
    o.insert(QStringLiteral("users"), array);
    return o;
}

} // namespace Proto

#endif // PROTOCOL_H
