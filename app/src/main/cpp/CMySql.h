#ifndef CMYSQL_H
#define CMYSQL_H

// 引入Android NDK兼容的MySQL头文件
#include <mysql/mysql.h>
// 引入Android日志头文件（替换cout）
#include <android/log.h>
// 引入STL容器头文件
#include <list>
#include <string>

// 定义Android Logcat日志宏（替代cout）
#define LOG_TAG "MYSQL_HELPER"
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

class CMySql {
public:
    // 构造/析构函数
    CMySql(void);
    ~CMySql(void);

    /**
     * 连接MySQL数据库
     * @param host 数据库服务器IP
     * @param user 用户名
     * @param pass 密码
     * @param db 数据库名
     * @param nport 端口（默认3306）
     * @return 连接成功返回true，失败返回false
     */
    bool ConnectMySql(char *host, char *user, char *pass, char *db, short nport = 3306);

    /**
     * 断开MySQL连接
     */
    void DisConnect();

    /**
     * 获取表数据（通用查询）
     * @param szSql 查询SQL语句
     * @param lstStr 输出结果列表
     * @return 查询成功返回true，失败返回false
     */
    bool GetTables(char* szSql, std::list<std::string>& lstStr);

    /**
     * 执行查询操作（指定列数）
     * @param szSql 查询SQL语句
     * @param nColumn 查询的列数
     * @param lstStr 输出结果列表
     * @return 查询成功返回true，失败返回false
     */
    bool SelectMySql(char* szSql, int nColumn, std::list<std::string>& lstStr);

    /**
     * 执行更新操作（INSERT/UPDATE/DELETE）
     * @param szSql 更新SQL语句
     * @return 执行成功返回true，失败返回false
     */
    bool UpdateMySql(char* szSql);

private:
    MYSQL* m_sock;          // MySQL连接句柄（保留原变量名，减少修改）
    MYSQL_RES* m_results;   // 查询结果集
    MYSQL_ROW m_record;     // 行记录
};

#endif // CMYSQL_H