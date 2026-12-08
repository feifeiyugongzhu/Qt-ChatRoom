#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QWidget>

class ChatServer;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;

class ServerWindow : public QWidget
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);

    void startListening(quint16 port);   // 供命令行自动模式使用
    void enableLogFile(const QString &path);
    void stopListening();

protected:
    void closeEvent(QCloseEvent *event) override;

private slots:
    void onStartButtonClicked();
    void onLogAdded(const QString &line);
    void onOnlineUsersChanged(const QStringList &users);
    void onRunningChanged(bool running);

private:
    void setupUi();

    ChatServer *m_server;
    QSpinBox *m_portBox;
    QPushButton *m_startButton;
    QLabel *m_statusLabel;
    QLabel *m_countLabel;
    QListWidget *m_userList;
    QPlainTextEdit *m_logView;
};

#endif // SERVERWINDOW_H
