#pragma once
#include <string.h>

#define _DEF_TCP_PORT			(678456)
#define _DEF_TCP_SERVER_IP		("192.168.3.222")
#define _DEF_NAME_MAX			(100)
#define _DEF_CONTENT_LEN		(4096)
#define _DEF_PROTOCOL_COUNT		(10)

// 协议头
#define _DEF_PROTOCOL_BASE		(1000)
// 注册
#define _DEF_REGISTER_RQ		(_DEF_PROTOCOL_BASE + 1)
#define _DEF_REGISTER_RS		(_DEF_PROTOCOL_BASE + 2)
// 登录
#define _DEF_LOGIN_RQ			(_DEF_PROTOCOL_BASE + 3)
#define _DEF_LOGIN_RS			(_DEF_PROTOCOL_BASE + 4)
// 好友信息
#define _DEF_FRIEND_INFO		(_DEF_PROTOCOL_BASE + 5)
// 聊天
#define _DEF_CHAT_RQ			(_DEF_PROTOCOL_BASE + 6)
#define _DEF_CHAT_RS			(_DEF_PROTOCOL_BASE + 7)
// 添加好友
#define _DEF_ADD_FRIEND_RQ		(_DEF_PROTOCOL_BASE + 8)
#define _DEF_ADD_FRIEND_RS		(_DEF_PROTOCOL_BASE + 9)
// 下线
#define _DEF_OFFLINE_RQ			(_DEF_PROTOCOL_BASE + 10)

// 定义结果
// 注册结果
#define _register_success		(0)
#define _register_name_exists	(1)
#define _register_tel_exists	(2)
// 登录结果
#define _login_success			(0)
#define _login_tel_not_exists	(1)
#define _login_password_error	(2)
// 用户状态
#define _status_online			(0)
#define _status_offline			(1)
// 发送结果
#define _send_success			(0)
#define _send_fail				(1)
// 添加好友结果
#define _add_friend_success		(0)
#define _add_friend_refuse		(1)
#define _add_friend_not_exists	(2)
#define _add_friend_offline		(3)

typedef int PackType;

// 注册请求：昵称、电话号码、密码
typedef struct _STRU_REGISTER_RQ{
    _STRU_REGISTER_RQ() :type(_DEF_REGISTER_RQ)
    {
        memset(name, 0, _DEF_NAME_MAX);
        memset(tel, 0, _DEF_NAME_MAX);
        memset(password, 0, _DEF_NAME_MAX);
    }
    PackType type;
    char name[_DEF_NAME_MAX];
    char tel[_DEF_NAME_MAX];
    char password[_DEF_NAME_MAX];
}_STRU_REGISTER_RQ;

// 注册回复：注册结果（成功、电话号码已被注册、昵称已经被注册）
typedef struct _STRU_REGISTER_RS {
    _STRU_REGISTER_RS():result(_register_tel_exists), type(_DEF_REGISTER_RS)
    {
    }
    PackType type;
    int result;
}_STRU_REGISTER_RS;

// 登录请求：电话号码、密码
typedef struct _STRU_LOGIN_RQ {
    _STRU_LOGIN_RQ():type(_DEF_LOGIN_RQ)
    {
        memset(tel, 0, _DEF_NAME_MAX);
        memset(password, 0, _DEF_NAME_MAX);
    }
    PackType type;
    char tel[_DEF_NAME_MAX];
    char password[_DEF_NAME_MAX];
}_STRU_LOGIN_RQ;

// 登录回复：登录结果（成功、手机号未注册、密码错误）
typedef struct _STRU_LOGIN_RS {
    _STRU_LOGIN_RS() :result(_login_password_error), type(_DEF_LOGIN_RS), id(0)
    {}
    PackType type;
    int id;
    int result;
}_STRU_LOGIN_RS;

// 好友信息：好友id、昵称、签名、头像id、状态
typedef struct _STRU_FRIEND_INFO {
    _STRU_FRIEND_INFO():friendId(0), iconId(0),status(_status_offline),type(_DEF_FRIEND_INFO)
    {
        memset(name, 0, _DEF_NAME_MAX);
        memset(feeling, 0, _DEF_NAME_MAX);
    }
    PackType type;
    int friendId;
    int iconId;
    int status;
    char name[_DEF_NAME_MAX];
    char feeling[_DEF_NAME_MAX];
}_STRU_FRIEND_INFO;

// 聊天请求：聊天内容、自己的id、好友的id
typedef struct _STRU_CHAT_RQ {
    _STRU_CHAT_RQ():userId(0), friendId(0),type(_DEF_CHAT_RQ)
    {
        memset(content, 0, _DEF_CONTENT_LEN);
    }
    PackType type;
    int userId;
    int friendId;
    char content[_DEF_CONTENT_LEN];
}_STRU_CHAT_RQ;

// 聊天回复：发送结果（发送成功、发送失败）
typedef struct _STRU_CHAT_RS {
    _STRU_CHAT_RS() :result(_send_fail), type(_DEF_CHAT_RS), friendId(0)
    {}
    PackType type;
    int friendId;
    int result;
}_STRU_CHAT_RS;

// 添加好友请求：自己的id、自己的昵称、好友的昵称
typedef struct _STRU_ADD_FRIEND_RQ {
    _STRU_ADD_FRIEND_RQ():userId(0), type(_DEF_ADD_FRIEND_RQ)
    {
        memset(userName, 0, _DEF_NAME_MAX);
        memset(friendName, 0, _DEF_NAME_MAX);
    }
    PackType type;
    int userId;
    char userName[_DEF_NAME_MAX];
    char friendName[_DEF_NAME_MAX];
}_STRU_ADD_FRIEND_RQ;

// 添加好友回复：结果（成功、好友不存在、拒绝添加、好友不在线）、好友的昵称、好友的id
typedef struct _STRU_ADD_FRIEND_RS {
    _STRU_ADD_FRIEND_RS():friendId(0), result(_add_friend_offline), type(_DEF_ADD_FRIEND_RS), userId(0)
    {
        memset(friendName, 0, _DEF_NAME_MAX);
    }
    PackType type;
    int result;
    int userId;
    int friendId;
    char friendName[_DEF_NAME_MAX];
}_STRU_ADD_FRIEND_RS;

// 下线请求：自己的id
typedef struct _STRU_OFFLINE_RQ {
    _STRU_OFFLINE_RQ():userId(0), type(_DEF_OFFLINE_RQ)
    {}
    PackType type;
    int userId;
}_STRU_OFFLINE_RQ;