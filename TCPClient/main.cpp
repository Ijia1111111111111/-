#include "tcpclient.h"
#include <QApplication>
#include"opewidget.h"
#include "online.h"
#include "friend.h"
#include<QMessageBox>
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // Online w;
    // w.show();
    // TcpClient w;
    // w.show();
    TcpClient::getInstance().show();
    // Friend w;
    // w.show();//好友界面
    // OpeWidget w;
    // w.show();//显示客户端内容
    return a.exec();
}
