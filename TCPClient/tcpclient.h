#ifndef TCPCLIENT_H
#define TCPCLIENT_H
#include <QFile>
#include <QWidget>
#include<QTcpSocket>
QT_BEGIN_NAMESPACE
#include"protocol.h"
#include"opewidget.h"
namespace Ui {
class TcpClient;
}
QT_END_NAMESPACE

class TcpClient : public QWidget
{
    Q_OBJECT

public:
    TcpClient(QWidget *parent = nullptr);
    ~TcpClient();
    void loadConfig();
    static TcpClient &getInstance();//静态单例，保证在哪都能访问到socket
    QTcpSocket &getTcpSocket();
    QString loginName();
    QString curPath();
public slots:
    void showConnect();
private slots:
    // void on_send_pb_clicked();

    void on_login_pb_clicked();

    void on_regist_pb_clicked();

    void on_cancel_pb_clicked();
    void recvMsg();

private:
    Ui::TcpClient *ui;
    QString m_strIP;
    quint16 m_usPort;
    QTcpSocket m_tcpSocket;//连接服务器，接收服务器数据
    QString m_strLoginName;
    QString m_strCurPath;//当前目录
};
#endif // TCPCLIENT_H
