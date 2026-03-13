 #include "friend.h"
#include"protocol.h"
#include"tcpclient.h"
#include<QInputDialog>
#include<QDebug>
#include "privatechat.h"
#include <QMessageBox.h>
Friend::Friend(QWidget *parent)
    : QWidget{parent}
{
    m_pShowMsgTE = new QTextEdit ;//显示信息
    m_pFriendListWidget =new QListWidget ; //显示好友列表
    m_pInputMsgLE = new QLineEdit;//信息输入框

    m_pDelFriendPB = new QPushButton("删除好友");//删除好友
    m_pFlushFriendPB = new QPushButton("刷新好友");//刷新在线好友
    m_pShowOnlineUsrPB = new QPushButton("显示在线用户");//在线好友
    m_pSearchUsrPB = new QPushButton("查找用户");//搜索好友
    m_pMsgSendPB = new QPushButton("发送信息");//发送信息
    m_pPrivateChatPB = new QPushButton("私聊好友");//私聊好友

    QVBoxLayout *pRightPBVBL = new QVBoxLayout;//垂直布局管理器，核心作用是：自动将界面控件按「从上到下」的垂直方向排列
    pRightPBVBL->addWidget(m_pDelFriendPB);
    pRightPBVBL->addWidget(m_pFlushFriendPB);
    pRightPBVBL->addWidget(m_pShowOnlineUsrPB,1);
    pRightPBVBL->addWidget(m_pSearchUsrPB);
    pRightPBVBL->addWidget(m_pPrivateChatPB);

    QHBoxLayout *pTopHBL = new QHBoxLayout;//水平	一行放多个按钮（左右）
    pTopHBL->addWidget(m_pShowMsgTE);
    pTopHBL->addWidget(m_pFriendListWidget);
    pTopHBL->addLayout(pRightPBVBL);//把「右侧按钮垂直布局（pRightPBVBL）」作为子布局添加到「顶部水平布局（pTopHBL）」中

    // addWidget	向布局中添加可视化控件（按钮、输入框等）	QWidget*（控件对象）	往书架的一层放 “书本”（具体物品）
    // addLayout	向布局中添加子布局（嵌套布局）	QLayout*（布局对象）	往书架的一层放 “小隔板”（再分区域）
    QHBoxLayout *pMsgHBL = new QHBoxLayout;
    pMsgHBL->addWidget(m_pInputMsgLE);
    pMsgHBL->addWidget(m_pMsgSendPB);

    m_pOnline = new Online;

    QVBoxLayout *pMain = new QVBoxLayout;
    pMain->addLayout(pTopHBL);
    pMain->addLayout(pMsgHBL);
    pMain->addWidget(m_pOnline);
    m_pOnline->hide();//显示在线用户刚开始不显示，当点击按钮之后才显示
    m_pOnline->setFixedSize(400, 200);//给显示在线好友界面加固定尺寸
    setLayout(pMain);//把你创建的布局对象（比如 pMain）绑定到当前窗口 / 控件上，让布局接管该窗口 / 控件内所有子元素的排版。
    connect(m_pShowOnlineUsrPB,SIGNAL(clicked(bool)),this,SLOT(showOnline()));
    connect(m_pSearchUsrPB,SIGNAL(clicked(bool))
            ,this,SLOT(searchUsr()));
    connect(m_pFlushFriendPB,SIGNAL(clicked(bool))
            ,this,SLOT(flushFriend()));
    connect(m_pDelFriendPB,SIGNAL(clicked(bool))
            ,this,SLOT(delFriend()));
    connect(m_pPrivateChatPB,SIGNAL(clicked(bool))
            ,this,SLOT(privateChat()));
    connect(m_pMsgSendPB,SIGNAL(clicked(bool))
            ,this,SLOT(groupChat()));
}
void Friend::showOnline()
{
    if(m_pOnline->isHidden())//如果这个窗口是隐藏的把他显示出来
    {
        m_pOnline->show();
        PDU *pdu = mkPDU(0);
        pdu->uiMsgType = ENUM_MSG_TYPE_ALL_ONLINE_REQUEST;
        TcpClient::getInstance().getTcpSocket().write((char*)pdu,pdu->uiPDULen);
        free(pdu);
        pdu = NULL;
    }
    else{
        m_pOnline->hide();
    }
}
void Friend::showAllOnlineUsr(PDU *pdu)
{
    if(NULL == pdu)
    {
        return;
    }
    m_pOnline->showUsr(pdu);
}
void Friend::searchUsr(){
    m_strSearchName = QInputDialog::getText(this,"搜索","用户名");
    if(!m_strSearchName.isEmpty()){
        qDebug()<<m_strSearchName;
        PDU *pdu = mkPDU(0);
        memcpy(pdu->caData,m_strSearchName.toStdString().c_str(),m_strSearchName.size());
        pdu->uiMsgType = ENUM_MSG_TYPE_SEARCH_USR_REQUEST;
        TcpClient::getInstance().getTcpSocket().write((char*)pdu,pdu->uiPDULen);
        free(pdu);
        pdu = NULL;
    }
}
void Friend::flushFriend(){
    QString strName =  TcpClient::getInstance().loginName();
    PDU *pdu = mkPDU(0);
    pdu->uiMsgType = ENUM_MSG_TYPE_FLUSH_FRIEND_REQUEST;
    memcpy(pdu->caData,strName.toStdString().c_str(),strName.size());
    TcpClient::getInstance().getTcpSocket().write((char*)pdu,pdu->uiPDULen);
    free(pdu);
    pdu = NULL;
}
void Friend::updataFriendList(PDU *pdu)
{
    if(NULL == pdu)
    {
        return;
    }
    m_pFriendListWidget->clear();
    uint uiSize = pdu->uiMsgLen/32;
    char caName[32] = {'\0'};
    for(uint i=0;i<uiSize;i++)
    {
        memcpy(caName,(char*)(pdu->caMsg)+i*32,32);
        m_pFriendListWidget->addItem(caName);
    }
}
void Friend::delFriend()
{   if(NULL != m_pFriendListWidget->currentItem())
    {
        QString strFriendName = m_pFriendListWidget->currentItem()->text();
        PDU *pdu = mkPDU(0);
        pdu->uiMsgType = ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST;
        QString strSelfName = TcpClient::getInstance().loginName();
        memcpy(pdu->caData,strSelfName.toStdString().c_str(),strSelfName.size());
        memcpy(pdu->caData+32,strFriendName.toStdString().c_str(),strFriendName.size());
        TcpClient::getInstance().getTcpSocket().write((char*)pdu,pdu->uiPDULen);
        free(pdu);
        pdu = NULL;
    }
}
void Friend::privateChat()
{
    if(NULL != m_pFriendListWidget->currentItem())
    {
        QString strChatName = m_pFriendListWidget->currentItem()->text();
        PrivateChat::getInstance().setChatName(strChatName);
        if(PrivateChat::getInstance().isHidden())
        {
            PrivateChat::getInstance().show();
        }
    }
    else
    {
        QMessageBox::warning(this,"私聊","选择私聊对象");
    }
}
void Friend::groupChat()
{
    QString strMsg = m_pInputMsgLE->text();//从m_pInputMsgLE中获取聊天信息
    if(!strMsg.isEmpty())
    {   m_pInputMsgLE->clear();
        PDU *pdu = mkPDU(strMsg.size()+1);
        pdu->uiMsgType = ENUM_MSG_TYPE_GROUP_CHAT_REQUEST;
        QString strName = TcpClient::getInstance().loginName();
        strncpy(pdu->caData,strName.toStdString().c_str(),strName.size());
        strncpy((char*)(pdu->caMsg),strMsg.toStdString().c_str(),strMsg.size());
        TcpClient::getInstance().getTcpSocket().write((char*)pdu,pdu->uiPDULen);
        free(pdu);
        pdu = NULL;
    }
    else
    {
        QMessageBox::warning(this,"群聊","信息不能为空");
        return;
     }
}
void Friend::updataGroupMsg(PDU *pdu)
{
    QString strMsg = QString("%1 says: %2").arg(pdu->caData).arg((char*)(pdu->caMsg));
    m_pShowMsgTE->append(strMsg);
}
