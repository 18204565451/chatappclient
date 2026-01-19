#include "CMySql.h"
#include <stdlib.h>
#include <string.h>

// 构造函数：适配Android NDK，修复内存管理
CMySql::CMySql(void)
{
    /* 
     * Android/Linux下mysql_init会自动分配内存，无需new MYSQL()
     * 原Windows代码的new MYSQL()会导致内存泄漏，此处修正
     */
    m_sock = mysql_init(NULL);
    if (m_sock == NULL) {
        LOGE("MySQL句柄初始化失败！");
    } else {
        // 字符集改为utf8mb4（适配Android默认编码，解决中文乱码）
        mysql_set_character_set(m_sock, "utf8mb4");
        LOGD("MySQL句柄初始化成功，字符集设置为utf8mb4");
    }
    m_results = NULL;
    m_record = NULL;
}

// 析构函数：适配Android NDK，修复内存释放逻辑
CMySql::~CMySql(void)
{
    // 先断开连接
    DisConnect();

    // Linux下mysql_init分配的内存由mysql_close自动释放，无需delete
    if (m_sock != NULL) {
        m_sock = NULL;
    }
    LOGD("MySQL对象析构完成");
}

// 断开连接：适配Linux Socket关闭逻辑
void CMySql::DisConnect()
{
    // 释放结果集
    if (m_results != NULL) {
        mysql_free_result(m_results);
        m_results = NULL;
    }

    // 关闭MySQL连接
    if (m_sock != NULL) {
        mysql_close(m_sock);
        m_sock = NULL;
        LOGD("MySQL连接已断开");
    }
}

// 连接数据库：替换cout为Android Log，适配NDK错误处理
bool CMySql::ConnectMySql(char *host, char *user, char *pass, char *db, short nport)
{
    // 参数校验
    if (host == NULL || user == NULL || pass == NULL || db == NULL || nport <= 0 || nport > 65535) {
        LOGE("连接参数非法：host=%s, user=%s, db=%s, port=%d", host, user, db, nport);
        return false;
    }

    if (m_sock == NULL) {
        LOGE("MySQL句柄未初始化，无法连接");
        return false;
    }

    // 设置自动重连（解决网络波动导致的连接断开）
    my_bool reconnect = 1;
    mysql_options(m_sock, MYSQL_OPT_RECONNECT, &reconnect);

    // 连接数据库（保留原CLIENT_MULTI_STATEMENTS参数）
    if (!mysql_real_connect(m_sock, host, user, pass, db, nport, NULL, CLIENT_MULTI_STATEMENTS)) {
        LOGE("连接数据库失败，原因：%s", mysql_error(m_sock));
        return false;
    }

    LOGD("连接数据库成功：%s:%d/%s", host, nport, db);
    return true;
}

// 获取表数据：适配Android日志，修复结果集处理
bool CMySql::GetTables(char* szSql, std::list<std::string>& lstStr)
{
    // 清空结果列表
    lstStr.clear();

    // 参数校验
    if (szSql == NULL || strlen(szSql) == 0 || m_sock == NULL) {
        LOGE("GetTables参数错误：szSql=%p, m_sock=%p", szSql, m_sock);
        return false;
    }

    // 执行SQL
    if (mysql_query(m_sock, szSql)) {
        LOGE("GetTables执行SQL失败：%s，原因：%s", szSql, mysql_error(m_sock));
        return false;
    }

    // 获取结果集
    m_results = mysql_store_result(m_sock);
    if (NULL == m_results) {
        LOGE("GetTables获取结果集失败：%s", mysql_error(m_sock));
        return false;
    }

    // 遍历结果集
    while ((m_record = mysql_fetch_row(m_results)) != NULL) {
        if (m_record[0] != NULL) {
            lstStr.push_back(m_record[0]);
        } else {
            lstStr.push_back("");
        }
    }

    LOGD("GetTables执行成功，返回%d条数据", lstStr.size());
    return true;
}

// 执行查询：替换cout为Android Log，增强容错性
bool CMySql::SelectMySql(char* szSql, int nColumn, std::list<std::string>& lstStr)
{
    // 清空结果列表
    lstStr.clear();

    // 参数校验
    if (szSql == NULL || strlen(szSql) == 0 || nColumn <= 0 || m_sock == NULL) {
        LOGE("SelectMySql参数错误：szSql=%p, nColumn=%d, m_sock=%p", szSql, nColumn, m_sock);
        return false;
    }

    // 执行SQL
    if (mysql_query(m_sock, szSql)) {
        LOGE("SelectMySql执行SQL失败：%s，原因：%s", szSql, mysql_error(m_sock));
        return false;
    }

    // 获取结果集
    m_results = mysql_store_result(m_sock);
    if (NULL == m_results) {
        LOGE("SelectMySql获取结果集失败：%s", mysql_error(m_sock));
        return false;
    }

    // 遍历结果集
    while ((m_record = mysql_fetch_row(m_results)) != NULL) {
        for (int i = 0; i < nColumn; i++) {
            if (m_record[i] == NULL) {
                lstStr.push_back("");
            } else {
                lstStr.push_back(m_record[i]);
            }
        }
    }

    LOGD("SelectMySql执行成功，返回%d条数据", lstStr.size());
    return true;
}

// 执行更新：增强参数校验，适配Android日志
bool CMySql::UpdateMySql(char* szSql)
{
    // 参数校验
    if (szSql == NULL || strlen(szSql) == 0 || m_sock == NULL) {
        LOGE("UpdateMySql参数错误：szSql=%p, m_sock=%p", szSql, m_sock);
        return false;
    }

    // 执行SQL
    if (mysql_query(m_sock, szSql)) {
        LOGE("UpdateMySql执行SQL失败：%s，原因：%s", szSql, mysql_error(m_sock));
        return false;
    }

    // 打印影响行数
    LOGD("UpdateMySql执行成功，影响行数：%lld", mysql_affected_rows(m_sock));
    return true;
}