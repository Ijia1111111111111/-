#ifndef MYTCPSOCKET_H
#define MYTCPSOCKET_H
#include <QTcpSocket>
#include"protocol.h"
#include"opedb.h"
#include<QdIR>
class MyTcpSocket : public QTcpSocket
{
    Q_OBJECT
public:
    explicit MyTcpSocket(QObject *parent = nullptr);
    QString getName();
signals:
    void offline(MyTcpSocket *mysocket);

public slots:
    // 函数名、参数必须和connect里的完全一致（无参数）
    void recvMsg();
    void clientOffline();//处理用户下线
private:
    QString m_strName;
};

#endif // MYTCPSOCKET_H
