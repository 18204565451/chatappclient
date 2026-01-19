#ifndef CKERNEL_H
#define CKERNEL_H

#include <QMap>
#include <QObject>
#include "net/def.h"
#include "useritem.h"
#include "chatdialog.h"
#include "friendlist.h"
#include "logindialog.h"
#include "mediator/TcpClientMediator.h"

// 定义函数指针
class CKernel;
typedef void (CKernel::* PFUN)(char* data, int len, long lfrom);

class CKernel : public QObject
{
    Q_OBJECT
public:
    explicit CKernel(QObject *parent = nullptr);
    ~CKernel();

    // utf8转gb312
    void utf8ToGb2312(QString src, char* dst, int len);
    // gb2312转utf8
    QString gb2312ToUtf8(char* src);

    // 协议头数组初始化
    void initProtocol();

    // 处理注册回复
    void dealRegisterRs(char* data, int len, long lfrom);

    // 处理登录回复
    void dealLoginRs(char* data, int len, long lfrom);

    // 处理好友信息
    void dealFriendInfo(char* data, int len, long lfrom);

    // 处理聊天请求（B用户）
    void dealChatRq(char* data, int len, long lfrom);
    // 处理聊天回复（A用户）
    void dealChatRs(char* data, int len, long lfrom);

    // 处理下线请求（B用户）
    void dealOfflineRq(char* data, int len, long lfrom);

    // 处理添加好友请求（B用户）
    void dealAddFriendRq(char* data, int len, long lfrom);
    // 处理添加好友回复（A用户）
    void dealAddFriendRs(char* data, int len, long lfrom);
signals:

private slots:
    // 处理所有接收到的数据
    void slot_dealData(char* data, int len, long lfrom);
    // 处理注册信息，发给服务端
    void slot_registerMessage(QString name, QString tel, QString password);
    // 处理登录信息，发给服务端
    void slot_loginMessage(QString tel, QString password);
    // 显示跟当前好友的聊天窗口
    void slot_showChatDlg(int id);
    // 处理聊天内容，发给服务端
    void slot_sendChatMessage(int friendId, QString content);
    // 处理关闭程序的信号
    void slot_closeProcess();
    // 处理退出程序的信号
    void slot_exitProcess();
    // 通知kernel要添加好友
    void slot_addFriend();
private:
    int m_id;
    QString m_name;
    IMediator* m_pMediator;
    FriendList* m_pFriendList;
    LoginDialog* m_pLoginDlg;
    // 定义函数指针数组
    PFUN m_protocolToFun[_DEF_PROTOCOL_COUNT];
    // 保存好友的id和useritem（QT控件回收机制：子控件由父控件回收）
    QMap<int, useritem*> m_mapIdToUseritem;
    // 保存聊天窗口
    QMap<int, ChatDialog*> m_mapIdToChatdlg;
};

#endif // CKERNEL_H
