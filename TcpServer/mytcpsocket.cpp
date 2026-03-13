#include "mytcpsocket.h"
#include<QDebug>
#include "mytcpserver.h"
#include<QDir>
#include<QFileInfoList>
MyTcpSocket::MyTcpSocket(QObject *parent)
    : QTcpSocket{parent}
{
    connect(this,SIGNAL(readyRead()),this,SLOT(recvMsg()));
    connect(this,SIGNAL(disconnected()),this,SLOT(clientOffline()));
}

QString MyTcpSocket::getName()
{
    return m_strName;
}

void MyTcpSocket::recvMsg()//接收数据
{
    qDebug()<<this->bytesAvailable();
    uint uiPDULen = 0;
    this->read((char*)&uiPDULen,sizeof(uint));
    uint uiMsgLen = uiPDULen-sizeof(PDU);
    PDU *pdu = mkPDU(uiMsgLen);
    this->read((char*)pdu+sizeof(uint),uiPDULen-sizeof(uint));
    switch(pdu->uiMsgType)
    {
    case ENUM_MSG_TYPE_REGIST_REQUEST:{//注册操作
        char caName[32] = {'\0'};
        char caPwd[32] = {'\0'};
        strncpy(caName,pdu->caData,32);
        strncpy(caPwd,pdu->caData+32,32);
        bool ret = OpeDB::getInstance().handleRegist(caName,caPwd);
        PDU *respdu = mkPDU(0);
        respdu->uiMsgType =ENUM_MSG_TYPE_REGIST_RESPOND;
        if(ret)
      {
            strcpy(respdu->caData,REGIST_OK);
            m_strName = caName;
            QDir dir;
            dir.mkdir(QString("./%1").arg(caName));//创建文件夹
        }
          else
        {
          strcpy(respdu->caData,REGIST_FAILED);
      }
      write((char*)respdu,respdu->uiPDULen);
      free(respdu);
      respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_LOGIN_REQUEST:{//登录操作
        char caName[32] = {'\0'};//账号
        char caPwd[32] = {'\0'};//密码
        strncpy(caName,pdu->caData,32);
        strncpy(caPwd,pdu->caData+32,32);
       bool ret =  OpeDB::getInstance().handleLogin(caName,caPwd);//创建回复消息通信对象
        PDU *respdu = mkPDU(0);
        respdu->uiMsgType =ENUM_MSG_TYPE_LOGIN_RESPOND;
        if(ret)
        {
            strcpy(respdu->caData,LOGIN_OK);
            m_strName = QString(caName).trimmed();
        }
        else
        {
            strcpy(respdu->caData,LOGIN_FAILED);
        }
        write((char*)respdu,respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ALL_ONLINE_REQUEST://在线用户操作
    {

        QStringList ret =OpeDB::getInstance().handleAllOnline();//接收在线用户列表
        uint uiMsgLen = ret.size()*32;//定义一个变量，大小是ret列表中元素个数*32字节
        PDU *respdu = mkPDU(uiMsgLen);
        respdu->uiMsgType = ENUM_MSG_TYPE_ALL_ONLINE_RESPOND;
        for(int i=0;i<ret.size();i++){
             memcpy((char*)(respdu->caMsg)+i*32,ret.at(i).toStdString().c_str(),ret.at(i).size());
                      //   拷贝的地址             拷贝的数据                     拷贝的数据大小
        }
        write((char*)respdu,respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;

    }
    case ENUM_MSG_TYPE_SEARCH_USR_REQUEST:{//搜索用户
        int ret = OpeDB::getInstance().handleSearchUsr(pdu->caData);
        PDU*respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_SEARCH_USR_RESPOND;
        if(-1 == ret)
        {
            strcpy(respdu->caData,SEARCH_USR_NO);
        }
        else if(1 == ret)
        {
            strcpy(respdu->caData,SEARCH_USR_ONLINE);
        }
        else if(0 == ret)
        {
            strcpy(respdu->caData,SEARCH_USR_OFFLINE);
        }//将结果返回客户端
        write((char*)respdu,respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_REQUEST:{//添加好友
        char caPerName[32] = {'\0'};//账号
        char caName[32] = {'\0'};//密码
        strncpy(caPerName,pdu->caData,32);
        strncpy(caName,pdu->caData+32,32);
        int ret = OpeDB::getInstance().handleAddFriend(caPerName,caName);
        PDU *respdu = NULL;
        if(-1 == ret){
            respdu = mkPDU(0);
            respdu->uiMsgType =ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
            strcpy(respdu->caData,UNKNOW_ERROR);
            write((char*)respdu,respdu->uiPDULen);
            free(respdu);
            respdu = NULL;
        }
        else if(0 == ret){
            respdu = mkPDU(0);
            respdu->uiMsgType =ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
            strcpy(respdu->caData, EXISTED_FRIEND);
            write((char*)respdu,respdu->uiPDULen);
            free(respdu);
            respdu = NULL;
        }
        else if (1 == ret){
            MyTcpServer::getInstance().resend(caPerName,pdu);
        }
        else if (2 == ret){
            respdu = mkPDU(0);
            respdu->uiMsgType =ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
            strcpy(respdu->caData, ADD_FRIEND_OFFLINE);
            write((char*)respdu,respdu->uiPDULen);
            free(respdu);
            respdu = NULL;
        }
        else if (3 == ret){
            respdu = mkPDU(0);
            respdu->uiMsgType =ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
            strcpy(respdu->caData, ADD_FRIEND_NOEXTST);
            write((char*)respdu,respdu->uiPDULen);
            free(respdu);
            respdu = NULL;
        }
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_AGGREE: {//同意添加好友
        // 解析请求：caData[0-31] = 被添加人(同意者)，caData[32-63] = 请求添加人
        char caPerName[32] = {'\0'};   // 被添加人（当前用户）
        char caRequester[32] = {'\0'}; // 请求添加人
        strncpy(caPerName, pdu->caData, 32);
        strncpy(caRequester, pdu->caData + 32, 32);

        // 1. 数据库入库（双向好友关系）
        bool ret = OpeDB::getInstance().handleAddFriendAgree(caPerName, caRequester);
        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
        if (ret) {
            strcpy(respdu->caData, "add friend success");
        } else {
            strcpy(respdu->caData, "add friend failed");
        }

        // 2. 转发结果给请求添加人
        MyTcpServer::getInstance().resend(caRequester, respdu);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_ADD_FRIEND_REFUSE: {//拒绝添加好友
        // 解析请求：caData[32-63] = 请求添加人
        char caRequester[32] = {'\0'};
        strncpy(caRequester, pdu->caData + 32, 32);

        // 1. 构造拒绝结果
        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_RESPOND;
        strcpy(respdu->caData, "add friend refused");

        // 2. 转发拒绝结果给请求添加人
        MyTcpServer::getInstance().resend(caRequester, respdu);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_FLUSH_FRIEND_REQUEST://刷新好友列表
    {
        char caName[32] = {'\0'};
        strncpy(caName, pdu->caData, 32);
       QStringList ret = OpeDB::getInstance().handleFlushFriend(caName);
        uint uiMsgLen = ret.size()*32;
       PDU *respdu = mkPDU(uiMsgLen);
        respdu->uiMsgType = ENUM_MSG_TYPE_FLUSH_FRIEND_RESPOND;
        for(int i=0;i<ret.size();i++)
       {
            memcpy((char*)(respdu->caMsg)+i*32
                   ,ret.at(i).toStdString().c_str()
                   ,ret.at(i).size());
        }
        write((char*)respdu,respdu->uiPDULen);
        free(respdu);
        respdu = NULL;
        break;
    }
    case ENUM_MSG_TYPE_DELETE_FRIEND_REQUEST://删除好友
    {   char caSelName[32] = {'\0'};   // 被添加人（当前用户）
        char caFriendName[32] = {'\0'}; // 请求添加人
        strncpy(caSelName, pdu->caData, 32);
        strncpy(caFriendName, pdu->caData + 32, 32);
        OpeDB::getInstance().handleDelFriend(caSelName,caFriendName);

        PDU *respdu = mkPDU(0);
        respdu->uiMsgType = ENUM_MSG_TYPE_DELETE_FRIEND_RESPOND;
        strcpy(respdu->caData,DEL_FRIEND_OK);
        write((char*)respdu,respdu->uiPDULen);
        free(respdu);
        respdu = NULL;

        MyTcpServer::getInstance().resend(caFriendName,pdu);
        break;
    }
    case ENUM_MSG_TYPE_PRIVATE_CHAT_REQUEST://私聊好友
    {
        char caPerName[32] = {'\0'};
        memcpy(caPerName,pdu->caData+32,32);
        MyTcpServer::getInstance().resend(caPerName,pdu);
        break;
    }
    case ENUM_MSG_TYPE_GROUP_CHAT_REQUEST://群聊好友
    {
        char caName[32] = {'\0'};
        strncpy(caName, pdu->caData, 32);
        QStringList onlineFriend = OpeDB::getInstance().handleFlushFriend(caName);
        for(int i=0;i<onlineFriend.size();i++)
        {
            MyTcpServer::getInstance().resend(onlineFriend.at(i).toStdString().c_str(),pdu);

        }
        break;
    }
    case ENUM_MSG_TYPE_CREATE_DIR_REQUEST://创建文件夹
    {
        QDir dir;
        QString strCurPath = QString("%1").arg((char*)(pdu->caMsg));
        bool ret = dir.exists(strCurPath);
        PDU *respdu = NULL;
        if(ret)//当前目录存在
        {
            char caNewDir[32] = {'\0'};
            memcpy(caNewDir,pdu->caData+32,32);
            QString strNewPath = strCurPath+"/"+caNewDir;
            ret = dir.exists(strNewPath);
            if(ret)//创建的是同名文件夹
            {
                respdu = mkPDU(0);
                respdu->uiMsgType = ENUM_MSG_TYPE_CREATE_DIR_RESPOND;
                strcpy(respdu->caData,FILE_NAME_EXIST);
            }
            else
            {
                dir.mkdir(strNewPath);
                respdu = mkPDU(0);
                respdu->uiMsgType = ENUM_MSG_TYPE_CREATE_DIR_RESPOND;
                strcpy(respdu->caData,CREAT_DIR_OK);
            }
        }
        else//当前目录不存在
        {
            respdu = mkPDU(0);
            respdu->uiMsgType = ENUM_MSG_TYPE_CREATE_DIR_RESPOND;
            strcpy(respdu->caData,DIR_NO_EXIST);

        }
        write((char*)respdu,respdu->uiPDULen);
        break;
    }
    case ENUM_MSG_TYPE_FLUSH_FILE_REQUEST://创建文件夹
    {
        char *pCurPath = new char[pdu->uiMsgLen];
        memcpy(pCurPath,pdu->caMsg,pdu->uiMsgLen);
        QDir dir(pCurPath);
        QFileInfoList fileInfoList = dir.entryInfoList();
        for(int i=0;i<fileInfoList.size();i++)
        {
            qDebug()<<fileInfoList[i].fileName()<<fileInfoList[i].size();
        }
        break;
    }

        default:
        break;
    }

}

void MyTcpSocket::clientOffline()
{//更新数据库状态
    OpeDB::getInstance().handleOffline(m_strName.toStdString().c_str());
    emit offline(this);
}
