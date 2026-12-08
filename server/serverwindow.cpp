#include "serverwindow.h"
#include "chatserver.h"
#include "protocol.h"

#include <QCloseEvent>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QWidget(parent)
    , m_server(new ChatServer(this))
{
    setupUi();

    connect(m_server, &ChatServer::logAdded, this, &ServerWindow::onLogAdded);
    connect(m_server, &ChatServer::onlineUsersChanged, this, &ServerWindow::onOnlineUsersChanged);
    connect(m_server, &ChatServer::runningChanged, this, &ServerWindow::onRunningChanged);

    onRunningChanged(false);
    m_logView->appendPlainText(QStringLiteral("[提示] 设定端口后点“启动监听”，客户端即可连入本机 IP"));
}

void ServerWindow::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室服务器"));
    resize(820, 560);

    auto *controlBox = new QGroupBox(QStringLiteral("服务器控制"), this);
    m_portBox = new QSpinBox(controlBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(Proto::DefaultPort);
    m_startButton = new QPushButton(QStringLiteral("启动监听"), controlBox);
    m_statusLabel = new QLabel(controlBox);
    m_statusLabel->setObjectName(QStringLiteral("statusLabel"));

    auto *controlLayout = new QHBoxLayout(controlBox);
    controlLayout->addWidget(new QLabel(QStringLiteral("监听端口："), controlBox));
    controlLayout->addWidget(m_portBox);
    controlLayout->addWidget(m_startButton);
    controlLayout->addSpacing(20);
    controlLayout->addWidget(m_statusLabel);
    controlLayout->addStretch();

    auto *userBox = new QGroupBox(QStringLiteral("在线用户"), this);
    m_countLabel = new QLabel(QStringLiteral("共 0 人"), userBox);
    m_userList = new QListWidget(userBox);
    auto *userLayout = new QVBoxLayout(userBox);
    userLayout->addWidget(m_countLabel);
    userLayout->addWidget(m_userList);

    auto *logBox = new QGroupBox(QStringLiteral("服务器日志"), this);
    m_logView = new QPlainTextEdit(logBox);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(2000);
    auto *logLayout = new QVBoxLayout(logBox);
    logLayout->addWidget(m_logView);

    auto *bodyLayout = new QHBoxLayout;
    bodyLayout->addWidget(userBox, 1);
    bodyLayout->addWidget(logBox, 3);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(controlBox);
    mainLayout->addLayout(bodyLayout, 1);

    setStyleSheet(QStringLiteral(
        "QGroupBox { font-weight: bold; }"
        "QPlainTextEdit { font-family: 'Consolas','Microsoft YaHei'; font-size: 10pt; }"
        "QPushButton { padding: 5px 18px; }"));

    connect(m_startButton, &QPushButton::clicked, this, &ServerWindow::onStartButtonClicked);

    onRunningChanged(false);
}

void ServerWindow::startListening(quint16 port)
{
    m_portBox->setValue(port);
    if (!m_server->isListening() && m_server->startServer(port))
        onRunningChanged(true);
}

void ServerWindow::enableLogFile(const QString &path)
{
    m_server->setLogFile(path);
}

void ServerWindow::stopListening()
{
    m_server->stopServer();
    onRunningChanged(false);
}

void ServerWindow::closeEvent(QCloseEvent *event)
{
    m_server->stopServer();
    QWidget::closeEvent(event);
}

void ServerWindow::onStartButtonClicked()
{
    if (m_server->isListening())
        stopListening();
    else
        startListening(static_cast<quint16>(m_portBox->value()));
}

void ServerWindow::onLogAdded(const QString &line)
{
    m_logView->appendPlainText(line);
}

void ServerWindow::onOnlineUsersChanged(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
    m_countLabel->setText(QStringLiteral("共 %1 人").arg(users.size()));
}

void ServerWindow::onRunningChanged(bool running)
{
    m_portBox->setEnabled(!running);
    if (running) {
        m_startButton->setText(QStringLiteral("停止监听"));
        m_statusLabel->setText(QStringLiteral("● 正在监听"));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #1B7F3B;"));
    } else {
        m_startButton->setText(QStringLiteral("启动监听"));
        m_statusLabel->setText(QStringLiteral("● 已停止"));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #B23B3B;"));
        m_userList->clear();
        m_countLabel->setText(QStringLiteral("共 0 人"));
    }
}
