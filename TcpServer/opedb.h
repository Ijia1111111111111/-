#ifndef OPEDB_H
#define OPEDB_H

#include <QObject>
#include<QSqlDatabase>//查询数据库
#include<QSqlQuery>//连接数据库
#include<QStringList>
class OpeDB : public QObject
{
    Q_OBJECT
public:
    explicit OpeDB(QObject *parent = nullptr);
    static OpeDB& getInstance();//OpeDB的声明
    void init();//连接初始化函数
    ~OpeDB();\

    bool handleRegist(const char *name,const char*pwd);//处理注册
    bool handleLogin(const char *name,const char*pwd);//处理登录
    void handleOffline(const char *name);
    QStringList handleAllOnline();
    int handleSearchUsr(const char *name);
    int handleAddFriend(const char *pername,const char *name);
    bool handleAddFriendAgree(const char *pername, const char *name); // 同意添加好友（入库）
    QStringList handleFlushFriend(const char *name);
    bool handleDelFriend(const char *name,const char *pername);
signals://实现 Qt 程序中对象间的通信，声明函数

public slots://具体函数功能

private:
    QSqlDatabase m_db;//类的私有成员区域声明了一个 QSqlDatabase 类型的对象 m_db
};//QSqlDatabase用于连接数据库

#endif // OPEDB_H
