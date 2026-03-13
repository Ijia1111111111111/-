#ifndef MYTCPSERVER_H
#define MYTCPSERVER_H
#include <QMap> // 新增头文件
#include <QTcpServer>
#include<QList>
#include"mytcpsocket.h"
class MyTcpServer : public QTcpServer//想让这个类有信号槽机制必须有Q_OBJECT宏
{                        //它继承public QTcpServer而public QTcpServer继承public QObject
    Q_OBJECT
public:
    MyTcpServer();
    static MyTcpServer &getInstance();//确保整个程序只有一个MyTcpServer对象，且能通过这个静态函数全局访问
    QString getName();
    void incomingConnection(qintptr socketDescriptor);
    void resend(const char *pername,PDU *pdu);
private:
    QList<MyTcpSocket*> m_tcpSocketList;
    QString m_strName;
  static QMap<qintptr, QString> s_socketUserMap; // 新增：套接字描述符→用户名
public slots:
    void deleteSocket(MyTcpSocket *mysocket);
};

#endif // MYTCPSERVER_H
