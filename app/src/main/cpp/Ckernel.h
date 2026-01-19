#pragma once
#include "net/def.h"
#include "MySQL/CMySql.h"
#include "mediator/TcpServerMediator.h"
#include <iostream>
#include <map>

using namespace std;

// 定义函数指针
class CKernel;
typedef void (CKernel::* PFUN)(char* data, int len, long lfrom);

class CKernel {
public:
    CKernel();
    ~CKernel();

    // 打开服务器
    bool startServer();

    // 关闭服务器
    void closeServer();

    // 协议头数组初始化
    void initProtocol();

    // 处理所有接收到的数据
    void dealData(char* data, int len, long lfrom);

    // 处理注册请求
    void dealRegisterRq(char* data, int len, long lfrom);

    // 处理登录请求
    void dealLoginRq(char* data, int len, long lfrom);

    // 处理聊天请求
    void dealChatRq(char* data, int len, long lfrom);

    // 处理下线请求
    void dealOfflineRq(char* data, int len, long lfrom);

    // 处理添加好友请求
    void dealAddFriendRq(char* data, int len, long lfrom);

    // 处理添加好友回复
    void dealAddFriendRs(char* data, int len, long lfrom);

    // 查询自己以及好友的信息
    void getInfo(int userId);

    // 根据id查询信息
    void getInfoById(int id, _STRU_FRIEND_INFO* info);
public:
    static CKernel* pKernel;
private:
    IMediator* m_pMediator;
    CMySql m_sql;
    // 函数指针数组
    PFUN m_protocolToFun[_DEF_PROTOCOL_COUNT];
    // 登录成功以后保存用户的id和socket，下线的时候删除
    map<int, SOCKET> m_mapIdToSocket;
};