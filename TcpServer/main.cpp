#include "tcpserver.h"

#include <QApplication>
#include"opedb.h"
int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    OpeDB::getInstance().init();
    TcpServer w;
    w.setWindowTitle("服务器");
    w.show();
    return a.exec();
}
