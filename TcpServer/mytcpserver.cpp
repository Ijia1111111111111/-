#include "mytcpserver.h"
#include<QDebug>
MyTcpServer::MyTcpServer() {

}
MyTcpServer &MyTcpServer::getInstance()
{
    static MyTcpServer instance;
    return instance;
}

void MyTcpServer::incomingConnection(qintptr socketDescriptor)
{
    //测试输出
    qDebug()<<"new client connect";
    //创建自定义的TcpSocket对象
    MyTcpSocket *pTcpSocket = new MyTcpSocket;
    //将接收到的TcpSocket对象保存到自定义的TcpSocket对象中
    pTcpSocket->setSocketDescriptor(socketDescriptor);
    //将创建的TcpSocket对象添加到存储的List中
    m_tcpSocketList.append(pTcpSocket);
    //发出端口链接信号
    connect(pTcpSocket,SIGNAL(offline(MyTcpSocket*)),this,SLOT(deleteSocket(MyTcpSocket*)));
}
void MyTcpServer::resend(const char *pername,PDU *pdu){
    if(NULL == pername||NULL == pdu){
        return;
    }
    QString strName = pername;
    for(int i=0;i<m_tcpSocketList.size();i++){
        if(strName == m_tcpSocketList.at(i)->getName()){
            m_tcpSocketList.at(i)->write((char*)pdu,pdu->uiPDULen);
            break;
        }
    }
}
void MyTcpServer::deleteSocket(MyTcpSocket *mysocket)
{   //获取链表迭代器
    QList<MyTcpSocket*>::iterator iter = m_tcpSocketList.begin();
    for(;iter !=m_tcpSocketList.end();iter++){
        //如果找到这个客户端对象，则删除这个对象
        if(mysocket ==*iter){
            (*iter)->deleteLater();
            delete *iter;
            *iter = NULL;
            m_tcpSocketList.erase(iter);
            break;
        }
    }
}


