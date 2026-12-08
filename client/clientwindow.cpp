#include "clientwindow.h"
#include "chatclient.h"
#include "protocol.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QTextBrowser>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QWidget(parent)
    , m_client(new ChatClient(this))
{
    setupUi();

    connect(m_client, &ChatClient::connected, this, &ClientWindow::onConnected);
    connect(m_client, &ChatClient::closed, this, &ClientWindow::onClosed);
    connect(m_client, &ChatClient::loginResult, this, &ClientWindow::onLoginResult);
    connect(m_client, &ChatClient::userListChanged, this, &ClientWindow::onUserListChanged);
    connect(m_client, &ChatClient::chatArrived, this, &ClientWindow::onChatArrived);
    connect(m_client, &ChatClient::privateArrived, this, &ClientWindow::onPrivateArrived);
    connect(m_client, &ChatClient::systemArrived, this, &ClientWindow::onSystemArrived);
}

void ClientWindow::setupUi()
{
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(760, 580);

    auto *loginBox = new QGroupBox(QStringLiteral("连接设置"), this);
    m_nameEdit = new QLineEdit(loginBox);
    m_nameEdit->setPlaceholderText(QStringLiteral("昵称"));
    m_nameEdit->setMaximumWidth(150);
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), loginBox);
    m_hostEdit->setMaximumWidth(150);
    m_portBox = new QSpinBox(loginBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(Proto::DefaultPort);
    m_connectButton = new QPushButton(QStringLiteral("连接"), loginBox);
    m_statusLabel = new QLabel(QStringLiteral("● 未连接"), loginBox);

    auto *loginLayout = new QHBoxLayout(loginBox);
    loginLayout->addWidget(new QLabel(QStringLiteral("昵称："), loginBox));
    loginLayout->addWidget(m_nameEdit);
    loginLayout->addWidget(new QLabel(QStringLiteral("服务器："), loginBox));
    loginLayout->addWidget(m_hostEdit);
    loginLayout->addWidget(new QLabel(QStringLiteral("端口："), loginBox));
    loginLayout->addWidget(m_portBox);
    loginLayout->addWidget(m_connectButton);
    loginLayout->addWidget(m_statusLabel);
    loginLayout->addStretch();

    auto *userBox = new QGroupBox(QStringLiteral("在线用户"), this);
    m_countLabel = new QLabel(QStringLiteral("共 0 人"), userBox);
    m_userList = new QListWidget(userBox);
    auto *userLayout = new QVBoxLayout(userBox);
    userLayout->addWidget(m_countLabel);
    userLayout->addWidget(m_userList);

    auto *chatBox = new QGroupBox(QStringLiteral("聊天记录"), this);
    m_chatView = new QTextBrowser(chatBox);
    auto *chatLayout = new QVBoxLayout(chatBox);
    chatLayout->addWidget(m_chatView);

    auto *centerLayout = new QHBoxLayout;
    centerLayout->addWidget(userBox, 1);
    centerLayout->addWidget(chatBox, 3);

    m_privateLabel = new QLabel(QStringLiteral("群聊模式"), this);
    m_inputEdit = new QLineEdit(this);
    m_inputEdit->setPlaceholderText(QStringLiteral("输入消息，回车发送"));
    m_sendButton = new QPushButton(QStringLiteral("发送"), this);

    auto *inputLayout = new QHBoxLayout;
    inputLayout->addWidget(m_privateLabel);
    inputLayout->addWidget(m_inputEdit, 1);
    inputLayout->addWidget(m_sendButton);

    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->addWidget(loginBox);
    mainLayout->addLayout(centerLayout, 1);
    mainLayout->addLayout(inputLayout);

    setStyleSheet(QStringLiteral(
        "QGroupBox { font-weight: bold; }"
        "QTextBrowser { font-family: 'Microsoft YaHei'; font-size: 10pt; }"
        "QPushButton { padding: 5px 18px; }"));

    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::onConnectButtonClicked);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::onSendButtonClicked);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ClientWindow::onSendButtonClicked);
    connect(m_userList, &QListWidget::itemDoubleClicked, this, &ClientWindow::onUserItemDoubleClicked);

    setConnectingState(false);
}

void ClientWindow::setLoginFields(const QString &name, const QString &host, quint16 port)
{
    m_nameEdit->setText(name);
    m_hostEdit->setText(host);
    m_portBox->setValue(port);
    setWindowTitle(QStringLiteral("聊天室客户端 - %1").arg(name));
}

void ClientWindow::connectNow()
{
    if (m_client->isConnected())
        return;
    if (m_nameEdit->text().trimmed().isEmpty()) {
        appendLine(QStringLiteral("<span style='color:#B23B3B;'>请先填写昵称</span>"));
        return;
    }
    setWindowTitle(QStringLiteral("聊天室客户端 - %1").arg(m_nameEdit->text().trimmed()));
    appendLine(QStringLiteral("<span style='color:#777777;'>正在连接 %1:%2 ……</span>")
                   .arg(m_hostEdit->text()).arg(m_portBox->value()));
    m_client->connectToServer(m_hostEdit->text().trimmed(),
                              static_cast<quint16>(m_portBox->value()),
                              m_nameEdit->text().trimmed());
}

void ClientWindow::disconnectNow()
{
    if (m_client->isConnected()) {
        m_client->disconnectFromServer();
        appendLine(QStringLiteral("<span style='color:#777777;'>已请求断开</span>"));
    }
}

void ClientWindow::setPrivateTarget(const QString &name)
{
    m_privateTarget = name;
    if (name.isEmpty())
        m_privateLabel->setText(QStringLiteral("群聊模式"));
    else
        m_privateLabel->setText(QStringLiteral("私聊 → %1").arg(name));
}

void ClientWindow::clearPrivateTarget()
{
    setPrivateTarget(QString());
}

void ClientWindow::sendText(const QString &text)
{
    const QString content = text.trimmed();
    if (content.isEmpty())
        return;
    if (!m_client->isConnected()) {
        appendLine(QStringLiteral("<span style='color:#B23B3B;'>还没连上服务器，消息发不出去</span>"));
        return;
    }

    if (m_privateTarget.isEmpty())
        m_client->sendChat(content);
    else
        m_client->sendPrivate(m_privateTarget, content);

    m_inputEdit->clear();
}

void ClientWindow::onConnectButtonClicked()
{
    if (m_client->isConnected()) {
        disconnectNow();
    } else {
        connectNow();
    }
}

void ClientWindow::onSendButtonClicked()
{
    sendText(m_inputEdit->text());
}

void ClientWindow::onConnected()
{
    setConnectingState(true);
    appendLine(QStringLiteral("<span style='color:#777777;'>已建立 TCP 连接，正在登录……</span>"));
}

void ClientWindow::onClosed(const QString &reason)
{
    setConnectingState(false);
    clearPrivateTarget();
    m_userList->clear();
    m_countLabel->setText(QStringLiteral("共 0 人"));
    appendLine(QStringLiteral("<span style='color:#B23B3B;'>%1</span>").arg(reason));
    emit closed();
}

void ClientWindow::onLoginResult(bool ok, const QString &text)
{
    if (ok) {
        appendLine(QStringLiteral("<span style='color:#1B7F3B;'>登录成功，欢迎进入聊天室</span>"));
    } else {
        appendLine(QStringLiteral("<span style='color:#B23B3B;'>登录失败：%1</span>").arg(text));
        m_client->disconnectFromServer();
    }
}

void ClientWindow::onUserListChanged(const QStringList &users)
{
    m_userList->clear();
    m_userList->addItems(users);
    m_countLabel->setText(QStringLiteral("共 %1 人").arg(users.size()));

    // 私聊对象掉线了就自动回到群聊模式
    if (!m_privateTarget.isEmpty() && !users.contains(m_privateTarget))
        clearPrivateTarget();
}

void ClientWindow::onChatArrived(const QString &from, const QString &text, const QString &time)
{
    const bool self = (from == m_client->userName());
    appendLine(QStringLiteral("<span style='color:#888888;'>[%1]</span> "
                              "<b style='color:%2'>%3：</b>%4")
                   .arg(time, self ? QStringLiteral("#1B7F3B") : QStringLiteral("#1F4E9C"),
                        from.toHtmlEscaped(), text.toHtmlEscaped()));
}

void ClientWindow::onPrivateArrived(const QString &from, const QString &to,
                                    const QString &text, bool outgoing, const QString &time)
{
    const QString head = outgoing
        ? QStringLiteral("我 → %1").arg(to.toHtmlEscaped())
        : QStringLiteral("%1 → 我").arg(from.toHtmlEscaped());
    appendLine(QStringLiteral("<span style='color:#888888;'>[%1]</span> "
                              "<b style='color:#8A5A00;'>【私聊】%2：</b>%3")
                   .arg(time, head, text.toHtmlEscaped()));
}

void ClientWindow::onSystemArrived(const QString &text, const QString &time)
{
    appendLine(QStringLiteral("<span style='color:#777777;'>[%1] %2</span>")
                   .arg(time, text.toHtmlEscaped()));
}

void ClientWindow::onUserItemDoubleClicked()
{
    QListWidgetItem *item = m_userList->currentItem();
    if (!item)
        return;
    if (item->text() == m_client->userName())
        setPrivateTarget(QString());            // 双击自己 = 回到群聊
    else
        setPrivateTarget(item->text());
    m_inputEdit->setFocus();
}

void ClientWindow::appendLine(const QString &html)
{
    m_chatView->append(html);
}

void ClientWindow::setConnectingState(bool connected)
{
    m_nameEdit->setEnabled(!connected);
    m_hostEdit->setEnabled(!connected);
    m_portBox->setEnabled(!connected);
    m_connectButton->setText(connected ? QStringLiteral("断开") : QStringLiteral("连接"));
    if (connected) {
        m_statusLabel->setText(QStringLiteral("● 已连接"));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #1B7F3B;"));
    } else {
        m_statusLabel->setText(QStringLiteral("● 未连接"));
        m_statusLabel->setStyleSheet(QStringLiteral("color: #B23B3B;"));
    }
}
