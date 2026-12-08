#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QWidget>

class ChatClient;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTextBrowser;

class ClientWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);

    // 下面几个是给命令行自动模式用的，等价于用户手动点按钮、敲回车
    void setLoginFields(const QString &name, const QString &host, quint16 port);
    void connectNow();
    void disconnectNow();
    void setPrivateTarget(const QString &name);
    void sendText(const QString &text);

signals:
    void closed();

private slots:
    void onConnectButtonClicked();
    void onSendButtonClicked();
    void onConnected();
    void onClosed(const QString &reason);
    void onLoginResult(bool ok, const QString &text);
    void onUserListChanged(const QStringList &users);
    void onChatArrived(const QString &from, const QString &text, const QString &time);
    void onPrivateArrived(const QString &from, const QString &to, const QString &text,
                          bool outgoing, const QString &time);
    void onSystemArrived(const QString &text, const QString &time);
    void onUserItemDoubleClicked();

private:
    void setupUi();
    void appendLine(const QString &html);
    void setConnectingState(bool connected);
    void clearPrivateTarget();

    ChatClient *m_client;
    QLineEdit *m_nameEdit;
    QLineEdit *m_hostEdit;
    QSpinBox *m_portBox;
    QPushButton *m_connectButton;
    QLabel *m_statusLabel;
    QLabel *m_countLabel;
    QLabel *m_privateLabel;
    QListWidget *m_userList;
    QTextBrowser *m_chatView;
    QLineEdit *m_inputEdit;
    QPushButton *m_sendButton;
    QString m_privateTarget;
};

#endif // CLIENTWINDOW_H
