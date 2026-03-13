#include "opedb.h"
#include<QMessageBox>
#include<QDebug>
OpeDB::OpeDB(QObject *parent)
    : QObject{parent}
{
    m_db= QSqlDatabase::addDatabase("QSQLITE");
}//告诉qt连接的数据库是sqlite3

OpeDB &OpeDB::getInstance()//getInstance是OpeDB的成员函数
//&函数返回OpeDB类的引用，避免返回时拷贝新对象
{
    static OpeDB instance;
    return instance;
}

void OpeDB::init()
{
    m_db.setHostName("localhost");//设置数据库服务器的主机地址（告诉程序要连接的数据库装在哪台机器上）；
    m_db.setDatabaseName("C:\\Users\\33788\\Documents\\TcpServer\\cloud.db");//设置要连接的具体数据库名 / 文件路径（告诉程序连接服务器上的哪个数据库）；
    if(m_db.open()){
        QSqlQuery query;
        query.exec("select * from usrInfo");
        while(query.next())
        {
            QString data = QString("%1,%2,%3").arg(query.value(0).toString()).arg(query.value(1).toString()).arg(query.value(2).toString());
            qDebug()<<data;
            //服务器重启后所有用户应该是离线状态
            handleOffline(query.value(1).toString().toStdString().c_str());
        }}
    else{
        QMessageBox::critical(NULL,"打开数据库","打开数据库失败");
    }
    }

OpeDB::~OpeDB()
{
    m_db.close();
}

bool OpeDB::handleRegist(const char *name, const char *pwd)
{
    if(NULL==name||NULL==pwd){
        return false;
    }
    QString data = QString("insert into usrInfo(name,pwd) values(\'%1\',\'%2\')").arg(name).arg(pwd);
    QSqlQuery query;
    return query.exec(data);
}

bool OpeDB::handleLogin(const char *name, const char *pwd)
{
    if(NULL==name||NULL==pwd){
        return false;
    }
    QString data = QString("select * from usrInfo where name = \'%1\' and pwd = \'%2\' and online = 0").arg(name).arg(pwd);
    QSqlQuery query;
     query.exec(data);
    if(query.next()){
         data = QString("update usrInfo set online = 1 where name = \'%1\'").arg(name);
         query.exec(data);
         return true;
    }
    else{
        return false;
    }
}

void OpeDB::handleOffline(const char *name)
{
    if(NULL==name){
        return;
    }
    QString data = QString("UPDATE usrInfo set online = 0 where name= '%1'").arg(name);
    QSqlQuery query;
    //执行更新操作
    query.exec(data);
}
QStringList OpeDB::handleAllOnline(){
    QString data = QString("select name from usrInfo where online = 1");
    QSqlQuery query;//查询语句
    //执行更新操作
    query.exec(data);
    QStringList result;
    result.clear();
    while(query.next()){
        result.append(query.value(0).toString());//apend容器的追加函数：把括号内的内容添加到 result 的末尾
        //value(0)表示从第0行开始
        //toString将数据库返回的数据转换为QString类型
    }
    return result;

}
int OpeDB::handleSearchUsr(const char *name)
{
    if(NULL == name)
    {
        return -1;
    }
    QString data = QString("select online from usrInfo where name = \'%1\'").arg(name);
    QSqlQuery query;
    query.exec(data);
    if(query.next())
    {
        int ret = query.value(0).toInt();
        if(1 == ret)
        {
            return 1;
        }
        else if(0 == ret)
        {
                return 0;
        }
    }
    else{
        return -1;
    }

}
int OpeDB::handleAddFriend(const char *pername,const char *name){
    if(NULL == pername || NULL ==name)
    {
        return -1;
    }
    QString data = QString("select * from friend where (id=(select id from usrInfo where name = \'%1\')and friendId = (select id from usrInfo where name = \'%2\'))"
                           "or (id=(select id from usrInfo where name = \'%3\')and friendId = (select id from usrInfo where name = \'%4\'))")
                       .arg(pername).arg(name).arg(name).arg(pername);
    qDebug()<<data;
    QSqlQuery query;
    query.exec(data);
    if(query.next())
    {
        return 0;//双方已经是好友
    }
    else{
        data = QString("select online from usrInfo where name = \'%1\'").arg(name);
        QSqlQuery query;
        query.exec(data);
        if(query.next())
        {
            int ret = query.value(0).toInt();
            if(1 == ret)
            {
                return 1;//在线
            }
            else if(0 == ret)
            {
                return 2;//不在线
            }
        }
        else{
            return 3;//不存在
        }
    }
}
bool OpeDB::handleAddFriendAgree(const char *pername, const char *name)
{
    if (NULL == pername || NULL == name) {
        return false;
    }

    // 1. 获取双方的用户ID
    QString sqlId = QString("select id from usrInfo where name = \'%1\'").arg(pername);
    QSqlQuery query;
    query.exec(sqlId);
    if (!query.next()) { // 对方不存在
        return false;
    }
    int perId = query.value(0).toInt();

    query.exec(QString("select id from usrInfo where name = \'%1\'").arg(name));
    if (!query.next()) { // 自己不存在
        return false;
    }
    int myId = query.value(0).toInt();

    // 2. 插入双向好友关系（A->B 和 B->A）
    QString sqlInsert = QString("insert into friend(id, friendId) values(%1, %2),(%3, %4)")
                            .arg(perId).arg(myId).arg(myId).arg(perId);
    return query.exec(sqlInsert);
}
QStringList OpeDB::handleFlushFriend(const char * name)
{
    QStringList strFriendList;
    strFriendList.clear();
    if(NULL == name)
    {
        return strFriendList;
    }
    QString data = QString("select name from usrInfo where online = 1 and id in (select id from friend where friendId = (select id from usrInfo where name = \'%1\'))").arg(name);
    QSqlQuery query;
    query.exec(data);
    while(query.next())
    {
       strFriendList.append(query.value(0).toString());
    }
    query.clear();
     data = QString("select name from usrInfo where online = 1 and id in (select friendId from friend where id = (select id from usrInfo where name = \'%1\'))").arg(name);
    query.exec(data);
    while(query.next())
    {
        //strFriendList.append(query.value(0).toString());
    }
    return strFriendList;
}
bool OpeDB::handleDelFriend(const char *name,const char *friendName)
{
    if(NULL == name || NULL == friendName)
    {
        return false;
    }
    QString data = QString("delete from friend where id = (select id from usrInfo where name = \'%1\') and friendId = (select id from usrInfo where name = \'%2\')").arg(name).arg(friendName);
    QSqlQuery query;
    query.exec(data);
    data = QString("delete from friend where id = (select id from usrInfo where name = \'%1\') and friendId = (select id from usrInfo where name = \'%2\')").arg(friendName).arg(name);
    query.exec(data);
    return true;
}
