#include "clientsession.h"
#include "protocol.h"

#include <QAbstractSocket>
#include <QMetaObject>
#include <QTcpSocket>
#include <QThread>

#include <cstdio>

ClientSession::ClientSession(qintptr socketDescriptor)
    : m_descriptor(socketDescriptor)
{
}

ClientSession::~ClientSession()
{
    // 走到这里时已经在工作线程里，socket 是它的子对象，会一起析构
    m_socket = nullptr;
}

void ClientSession::start()
{
    m_thread = new QThread;

    // 把自己挪到工作线程，之后所有槽函数都在那个线程里跑
    moveToThread(m_thread);

    connect(m_thread, &QThread::started, this, &ClientSession::onThreadStarted);
    connect(m_thread, &QThread::finished, this, &QObject::deleteLater);
    connect(this, &QObject::destroyed, m_thread, &QThread::deleteLater);

    m_thread->start();
}

void ClientSession::stop()
{
    if (!m_thread)
        return;
    m_thread->quit();
    m_thread->wait(3000);
    m_thread = nullptr;
}

void ClientSession::post(const QByteArray &packet)
{
    // 队列连接：即使调用者不是本线程，也只是把事件投递给本线程的循环，
    // 真正的 socket->write 一定发生在工作线程里
    QMetaObject::invokeMethod(this, "writePacket", Qt::QueuedConnection,
                              Q_ARG(QByteArray, packet));
}

void ClientSession::postClose()
{
    QMetaObject::invokeMethod(this, "closeSocket", Qt::QueuedConnection);
}

void ClientSession::onThreadStarted()
{
    // socket 在工作线程里创建，归属这个线程；描述符是从主线程的
    // QTcpServer::incomingConnection 里传过来的，这里接手即可
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientSession::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientSession::onSocketDisconnected);

    if (!m_socket->setSocketDescriptor(m_descriptor)) {
        std::fprintf(stderr, "setSocketDescriptor 失败\n");
        emit socketDisconnected(this);
        return;
    }
}

void ClientSession::onReadyRead()
{
    m_buffer.append(m_socket->readAll());

    // 一次读到的可能不足一条，也可能好几条，循环取干净
    QJsonObject msg;
    while (Proto::take(m_buffer, msg))
        emit packetReceived(this, msg);
}

void ClientSession::onSocketDisconnected()
{
    m_buffer.clear();
    emit socketDisconnected(this);
}

void ClientSession::writePacket(const QByteArray &packet)
{
    if (m_socket && m_socket->state() == QAbstractSocket::ConnectedState)
        m_socket->write(packet);
}

void ClientSession::closeSocket()
{
    if (m_socket && m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
}
