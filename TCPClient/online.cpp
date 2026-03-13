#include "online.h"
#include "ui_online.h"
#include<QDebug>
#include"tcpclient.h"
#include<QMessageBox>
Online::Online(QWidget *parent)
    : QWidget(parent)
    , ui(new Ui::Online)
{
    ui->setupUi(this);
}

Online::~Online()
{
    delete ui;
}
void Online::showUsr(PDU *pdu)
{    ui->online_lw->clear();
    if(NULL == pdu)
    {
        return;
    }
    uint uiSize = pdu->uiMsgLen / 32;
    char caTmp[32];
    for(uint i = 0 ; i < uiSize; i++){
        memcpy(caTmp, (char*)(pdu->caMsg) + i * 32, 32);
        ui->online_lw->addItem(caTmp);
    }

}

void Online::on_addFriend_pb_clicked()
{
    QListWidgetItem *pItem =  ui->online_lw->currentItem();
    if (pItem == nullptr) { // 增加空指针判断
        QMessageBox::warning(this, "提示", "请选择要添加的用户");
        return;
    }
    QString strPerUsrName = pItem->text().trimmed();//对方的用户名
    QString strLoginName = TcpClient::getInstance().loginName();//自己的名字

    PDU *pdu = mkPDU(0);
    pdu->uiMsgType = ENUM_MSG_TYPE_ADD_FRIEND_REQUEST;
    // 修复：用strncpy保证32字节且末尾补0
    strncpy(pdu->caData, strPerUsrName.toStdString().c_str(), 31);
    pdu->caData[31] = '\0'; // 手动补0，避免越界
    strncpy(pdu->caData+32, strLoginName.toStdString().c_str(), 31);
    pdu->caData[63] = '\0';

    TcpClient::getInstance().getTcpSocket().write((char*)pdu, pdu->uiPDULen);
    free(pdu);
    pdu = NULL;
}

