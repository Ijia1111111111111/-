#include "tcpclient.h"
#include "ui_tcpclient.h"
#include<QByteArray>
#include<QDebug>
#include<QMessageBox>
#include<QHostAddress>
#include"privatechat.h"
TcpClient::TcpClient(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::TcpClient)
{
    ui->setupUi(this);
    loadConfig();
    resize(500,300);//重设界面高和宽
    //连接过程
    connect(&m_tcpSocket,SIGNAL(connected()),this,SLOT(showConnect()));
    m_tcpSocket.connectToHost(QHostAddress(m_strIP),m_usPort);
    connect(&m_tcpSocket,SIGNAL(readyRead()),this,SLOT(recvMsg()));
    m_tcpSocket.connectToHost(QHostAddress(m_strIP),m_usPort);

}


TcpClient::~TcpClient()
{
    delete ui;
}

void TcpClient::loadConfig()
{
    QFile file(":/client.config");//打开文件
    if(file.open(QIODevice::ReadOnly))
    {
        QByteArray baData = file.readAll();//读取出所有的数据转换为字符串类型
        QString    strData =  baData.toStdString().c_str();
        file.close();
        strData.replace("\r\n"," ");
        QStringList strList = strData.split(" ");
        m_strIP = strList.at(0);
        m_usPort = strList.at(1).toUShort();//at返回QString元素，m_port是16字符短整形，利用toUShort转换类型
        qDebug()<<"ip:"<<m_strIP<<"port:"<<m_usPort;
    }
    else{
        QMessageBox::critical(this,"open config","open config fall");
    }
}
TcpClient &TcpClient::getInstance(){
    static TcpClient instance;
    return instance;
}
QTcpSocket &TcpClient::getTcpSocket(){
    return m_tcpSocket;
}
void TcpClient::showConnect()
{
    QMessageBox::information(this,"连接服务器","连接服务器成功");
}

// void TcpClient::on_send_pb_clicked()
// {
//     QString strMsg = ui->lineEdit->text();
//     if(!strMsg.isEmpty()){
//         PDU *pdu = mkPDU(strMsg.size());
//         pdu->uiMsgType = 8888;
//         memcpy(pdu->caMsg,strMsg.toStdString().c_str(),strMsg.size());
//         m_tcpSocket.write((char*)pdu,pdu->uiPDULen);
//         free(pdu);
//         pdu=NULL;
//     }
//     else{
//         QMessageBox::warning(this,"发送信息","发送的信息不能为空");
//     }
// }


void TcpClient::on_login_pb_clicked()
{
    QString strName = ui->name_le->text();//获得界面上的用户名
    QString strPwd = ui->pwd_le->text();//获得界面上的密码
    if(!strName.isEmpty()&&!strPwd.isEmpty()) {
        m_strLoginName = strName;
        PDU *pdu = mkPDU(0);
        pdu->uiMsgType = ENUM_MSG_TYPE_LOGIN_REQUEST;
        strncpy(pdu->caData,strName.toStdString().c_str(),32);
        strncpy(pdu->caData+32,strPwd.toStdString().c_str(),32);
        m_tcpSocket.write((char*)pdu,pdu->uiPDULen);
        free(pdu);
        pdu = NULL;

    }
    else{
        QMessageBox::critical(this,"登录","登录失败，用户名或密码为空");


    }
}


void TcpClient::on_regist_pb_clicked()//注册用户名唯一
{
    QString strName = ui->name_le->text();//获得界面上的用户名
    QString strPwd = ui->pwd_le->text();//获得界面上的密码
    if(!strName.isEmpty()&&!strPwd.isEmpty()) {

        PDU *pdu = mkPDU(0);
       pdu->uiMsgType = ENUM_MSG_TYPE_REGIST_REQUEST;
        strncpy(pdu->caData,strName.toStdString().c_str(),32);
        strncpy(pdu->caData+32,strPwd.toStdString().c_str(),32);
        m_tcpSocket.write((char*)pdu,pdu->uiPDULen);
        free(pdu);
        pdu = NULL;
    }
    else{
    QMessageBox::critical(this,"注册","注册失败，用户名或密码为空");


    }
}


void TcpClient::on_cancel_pb_clicked()
{

}
QString TcpClient::loginName(){
    return m_strLoginName;
}
QString TcpClient::curPath()
{
    return m_strCurPath;
}
void TcpClient::recvMsg()
{
    qDebug()<< m_tcpSocket.bytesAvailable();
    uint uiPDULen = 0;
    m_tcpSocket.read((char*)&uiPDULen,sizeof(uint));
    uint uiMsgLen = uiPDULen-sizeof(PDU);
    PDU *pdu = mkPDU(uiMsgLen);
     m_tcpSocket.read((char*)pdu+sizeof(uint),uiPDULen-sizeof(uint));
    switch(pdu->uiMsgType)
    {    case ENUM_MSG_TYPE_REGIST_RESPOND:{
        if(0==strcmp(pdu->caData,REGIST_OK)){
            QMessageBox::information(this,"注册",REGIST_OK);
        }
        else if(0==strcmp(pdu->caData,REGIST_FAILED)){
            QMessageBox::warning(this,"注册",REGIST_FAILED);
        }
        break;
    }
    case ENUM_MSG_TYPE_LOGIN_RESPOND:{
        if(0==strcmp(pdu->caData,LOGIN_OK))
        {
            m_strCurPath = QString("./%1").arg(m_strLoginName);
            QMessageBox::information(this,"登录",LOGIN_OK);
            OpeWidget::getInstance().show();//登录成功显示好友，图书界面
            this->hide();//隐藏登录界面
        }
       else if(0==strcmp(pdu->caData,LOGIN_FAILED)){
            QMessageBox::warning(this,"登录",LOGIN_FAILED);
        }
        break;
    }
    case ENUM_MSG_TYPE_ALL_ONLINE_RESPOND:
    {
        OpeWidget::getInstance().getFriend()->showAllOnlineUsr(pdu);
        break;
    }
    case ENUM_MSG_TYPE_SEARCH_USR_RESPOND:
    {
        if(0 == strcmp(SEARCH_USR_NO,pdu->caData)){
            QMessageBox::information(this,"搜索",QString("%1: not exist").arg(OpeWidget::getInstance().getFriend()->m_strSearchName));
        }
        else if(0 == strcmp(SEARCH_USR_ONLINE,pdu->caData)){
            QMessageBox::information(this,"搜索",QString("%1: online").arg(OpeWidget::getInstance().getFriend()->m_strSearchName));

        }
        else if(0 == strcmp(SEARCH_USR_OFFLINE,pdu->caData)){
            QMessageBox::information(this,"搜索",QString("%1: offline").arg(OpeWidget::getInstance().getFriend()->m_strSearchName));
        }
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_REQUEST:
    {
        char caPerName[32] = {'\0'};  // 被添加人（当前用户收到的请求）
        char caRequester[32] = {'\0'};// 请求添加人
        strncpy(caPerName, pdu->caData, 32);       // 原请求的被添加人
        strncpy(caRequester, pdu->caData+32, 32);  // 原请求的发起者

        int ret = QMessageBox::information(this,"添加好友",
                                           QString("%1 want to add you friend ?").arg(caRequester),
                                           QMessageBox::Yes,QMessageBox::No);

        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = (ret == QMessageBox::Yes) ? ENUM_MSG_TYPE_ADD_FRIEND_AGGREE : ENUM_MSG_TYPE_ADD_FRIEND_REFUSE;
        // 完整拷贝被添加人+请求人信息
        strncpy(respdu->caData, caPerName, 32);
        strncpy(respdu->caData+32, caRequester, 32);

        m_tcpSocket.write((char*)respdu,respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_RESPOND:
    {
        QString strResult = pdu->caData;
        QMessageBox::information(this, "添加好友结果", strResult);
        break;
    }
    case ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND:
    {
        OpeWidget::getInstance().getFriend()->updataFriendList(pdu);
        break;
    }
    case ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST:
    {   char caName[32] = {'\0'};
        memcpy(caName,pdu->caData,32);
        QMessageBox::information(this,"删除好友",QString("%1 删除你作为他的好友").arg(caName));
        break;
    }
    case ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND:
    {   QMessageBox::information(this,"删除好友","删除好友成功");
        break;
    }
    case ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST:
    {
        if(PrivateChat::getInstance().isHidden())
        {   PrivateChat::getInstance().show();
        }
        char caSendName[32] = {'\0'};
        memcpy(caSendName,pdu->caData,32);
        QString strSendName = caSendName;
        PrivateChat::getInstance().setChatName(strSendName);
        PrivateChat::getInstance().updataMsg(pdu);
        break;
    }
    case ENUM_MSG_TYPE_GROUP_CHAT_REQUEST:
    {
        OpeWidget::getInstance().getFriend()->updataGroupMsg(pdu);
        break;
    }
    case ENUM_MSG_TYPE_CREATE_DIR_RESPOND:
    {
        QMessageBox::information(this,"创建文件",pdu->caData);
        break;
    }

    default:
        break;
    }
    free(pdu);
    pdu = NULL;
}

