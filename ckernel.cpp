#include "ckernel.h"
#include <QMessageBox>
#include <QDebug>
#include <QTextCodec>
#include <QInputDialog>

CKernel::CKernel(QObject *parent) : QObject(parent)
{
    qDebug() << __func__;
    initProtocol();
    // new登录&注册窗口的对象
    m_pLoginDlg = new LoginDialog;
    m_pLoginDlg->show();

    // 绑定处理注册信息的信号和槽函数
    connect(m_pLoginDlg, &LoginDialog::sig_registerMessage,
            this, &CKernel::slot_registerMessage);

    // 绑定登录信息的信号和槽函数
    connect(m_pLoginDlg, &LoginDialog::sig_loginMessage,
            this, &CKernel::slot_loginMessage);

    // 绑定关闭程序的信号和槽函数
    connect(m_pLoginDlg, &LoginDialog::sig_closeProcess,
            this, &CKernel::slot_closeProcess);

    // 给好友列表界面new对象
    m_pFriendList = new FriendList;
    //m_pFriendList->show();

    // 绑定退出程序的信号和槽函数
    connect(m_pFriendList, &FriendList::sig_exitProcess,
            this, &CKernel::slot_exitProcess);

    // 绑定添加好友的信号和槽函数
    connect(m_pFriendList, &FriendList::sig_addFriend,
            this, &CKernel::slot_addFriend);

    // new 一个中介者类的对象
    m_pMediator = new TcpClientMediator;
    // 绑定处理所有数据的信号和槽函数
    connect(m_pMediator, SIGNAL(sig_dealData(char*, int, long)),
            this, SLOT(slot_dealData(char*, int, long)));
    // 打开客户端网络
    if (!m_pMediator->openNet()) {
        QMessageBox::about(m_pLoginDlg, "标题", "打开网络失败");
        exit(1);
    }
}

CKernel::~CKernel()
{
    qDebug() << __func__;
    if (m_pMediator) {
        m_pMediator->closeNet();
        delete m_pMediator;
        m_pMediator = nullptr;
    }
    if (m_pFriendList) {
        m_pFriendList->hide();
        delete m_pFriendList;
        m_pFriendList = nullptr;
    }
    if (m_pLoginDlg) {
        m_pLoginDlg->hide();
        delete m_pLoginDlg;
        m_pLoginDlg = nullptr;
    }

    for (auto ite = m_mapIdToChatdlg.begin(); ite != m_mapIdToChatdlg.end();) {
        ChatDialog* chat = ite.value();
        if (chat) {
            chat->hide();
            delete chat;
            chat = nullptr;
        }
        // 无效节点从map中移除
        ite = m_mapIdToChatdlg.erase(ite);
    }
}

// utf8转gb312
void CKernel::utf8ToGb2312(QString src, char *dst, int len)
{
    QTextCodec* tc = QTextCodec::codecForName("gb2312");
    QByteArray ba = tc->fromUnicode(src);
    strcpy_s(dst, len, ba.data());
}

// gb2312转utf8
QString CKernel::gb2312ToUtf8(char *src)
{
    QTextCodec* tc = QTextCodec::codecForName("gb2312");
    return tc->toUnicode(src);
}

// TODO:协议头数组初始化
void CKernel::initProtocol()
{
    qDebug() << __func__;
    // 数组初始化成全0
     memset(m_protocolToFun, 0, sizeof(m_protocolToFun));
    // 绑定协议头和处理函数
     m_protocolToFun[_DEF_REGISTER_RS - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealRegisterRs;
     m_protocolToFun[_DEF_LOGIN_RS	  - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealLoginRs;
     m_protocolToFun[_DEF_FRIEND_INFO   - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealFriendInfo;
     m_protocolToFun[_DEF_OFFLINE_RQ  - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealOfflineRq;
     m_protocolToFun[_DEF_CHAT_RQ     - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealChatRq;
     m_protocolToFun[_DEF_CHAT_RS     - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealChatRs;
     m_protocolToFun[_DEF_ADD_FRIEND_RQ - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealAddFriendRq;
     m_protocolToFun[_DEF_ADD_FRIEND_RS - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealAddFriendRs;
}

// 处理注册回复
void CKernel::dealRegisterRs(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_REGISTER_RS* rs = (_STRU_REGISTER_RS*)data;

    // 2、根据结果提示用户
    switch(rs->result) {
        case _register_success:
            QMessageBox::about(m_pLoginDlg, "提示", "注册成功");
            break;
        case _register_name_exists:
            QMessageBox::about(m_pLoginDlg, "提示", "注册失败，昵称已经被注册");
            break;
        case _register_tel_exists:
            QMessageBox::about(m_pLoginDlg, "提示", "注册失败，电话号码已经被注册");
            break;
        default:
            break;
    }
}

// 处理登录回复
void CKernel::dealLoginRs(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_LOGIN_RS* rs = (_STRU_LOGIN_RS*)data;

    // 2、根据结果提示用户
    switch (rs->result) {
        case _login_success:
            {
                // 页面跳转：隐藏登录界面，显示好友列表界面
                m_pLoginDlg->hide();
                m_pFriendList->show();
                // 保存自己的id
                m_id = rs->id;
            }
            break;
        case _login_tel_not_exists:
            QMessageBox::about(m_pLoginDlg, "提示", "登录失败，电话号码未注册");
            break;
        case _login_password_error:
            QMessageBox::about(m_pLoginDlg, "提示", "登录失败，密码错误");
            break;
        default:
            break;
    }
}

// 处理好友信息（自己和好友的信息）
void CKernel::dealFriendInfo(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_FRIEND_INFO* info = (_STRU_FRIEND_INFO*)data;
    QString name = gb2312ToUtf8(info->name);
    QString feeling = gb2312ToUtf8(info->feeling);

    // 2、判断是不是自己的信息
    qDebug() << info->friendId;
    qDebug() << m_id;
    if (info->friendId == m_id) {
        // 保存自己的信息
        m_name = name;
        // 是自己的信息，设置到界面上面
        m_pFriendList->setInfo(name, feeling, info->iconId);
        return;
    }

    // 3、是好友的信息，判断好友是否已经在列表上了
    if (m_mapIdToUseritem.count(info->friendId) > 0) {
        // 从列表上取出好友的useritem
        useritem* item = m_mapIdToUseritem[info->friendId];
        // 重新设置好友的信息
        item->setFriendInfo(info->friendId, name, feeling, info->iconId, info->status);
    } else {
        // 先new一个好友
        useritem* item = new useritem;
        // 设置好友的信息
        item->setFriendInfo(info->friendId, name, feeling, info->iconId, info->status);
        // 把好友加到列表上
        m_pFriendList->addFriend(item);
        // 保存好友的id和useritem
        m_mapIdToUseritem[info->friendId] = item;
        // 绑定显示聊天窗口的信号和槽函数
        connect(item, &useritem::sig_showChatDlg,
                this, &CKernel::slot_showChatDlg);

        // 创建一个聊天窗口
        ChatDialog* chat = new ChatDialog;
        // 设置窗口信息
        chat->setDialogInfo(info->friendId, name);
        // 在map中保存聊天窗口
        m_mapIdToChatdlg[info->friendId] = chat;
        // 绑定发送聊天内容的信号和槽函数
        connect(chat, &ChatDialog::sig_sendChatMessage,
                this, &CKernel::slot_sendChatMessage);
    }
}

// 处理聊天请求（B用户）
void CKernel::dealChatRq(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_CHAT_RQ* rq = (_STRU_CHAT_RQ*)data;

    // 2、找到聊天窗口，把聊天内容设置到窗口上，显示窗口
    if (m_mapIdToChatdlg.count(rq->userId) > 0) {
        ChatDialog* chat = m_mapIdToChatdlg[rq->userId];
        // 把聊天内容设置到窗口上
        chat->setChatMessage(rq->content);
        chat->showNormal();
    }
}

// 处理聊天回复（A用户）
void CKernel::dealChatRs(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_CHAT_RS* rs = (_STRU_CHAT_RS*)data;

    // 2、找到聊天窗口，显示好友不在线
    if (m_mapIdToChatdlg.count(rs->friendId) > 0) {
        ChatDialog* chat = m_mapIdToChatdlg[rs->friendId];
        // 显示好友不在线
        chat->setFriendOffline();
        chat->showNormal();
    }
}

// 处理下线请求（B用户）
void CKernel::dealOfflineRq(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_OFFLINE_RQ* rq = (_STRU_OFFLINE_RQ*)data;

    // 2、根据好友的id找到useritem
    if (m_mapIdToUseritem.count(rq->userId) > 0) {
        useritem* item = m_mapIdToUseritem[rq->userId];
        // 设置好友的状态为下线状态
        item->setFriendOffline();
    }
}

// 处理添加好友请求（B用户）
void CKernel::dealAddFriendRq(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_ADD_FRIEND_RQ* rq = (_STRU_ADD_FRIEND_RQ*)data;

    // 2、弹出询问窗口，是否同意添加好友
    _STRU_ADD_FRIEND_RS rs;
    if (QMessageBox::Yes == QMessageBox::question(m_pFriendList, "提示", QString("【%1】想添加你为好友，是否同意？").arg(rq->userName))) {
        rs.result = _add_friend_success;
    } else {
        rs.result = _add_friend_refuse;
    }
    rs.userId = rq->userId;
    rs.friendId = m_id;
    strcpy_s(rs.friendName, sizeof(rs.friendName), m_name.toStdString().c_str());

    // 3、把结果发给服务端
    m_pMediator->sendData((char*)&rs, sizeof(rs), 89);
}

// 处理添加好友回复（A用户）
void CKernel::dealAddFriendRs(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 1、拆包
    _STRU_ADD_FRIEND_RS* rs = (_STRU_ADD_FRIEND_RS*)data;
    QString name = gb2312ToUtf8(rs->friendName);

    // 2、根据结果提示用户
    switch(rs->result) {
        case _add_friend_success:
            QMessageBox::about(m_pFriendList, "提示", QString("添加【%1】为好友成功").arg(rs->friendName));
            break;
        case _add_friend_refuse:
            QMessageBox::about(m_pFriendList, "提示", QString("添加【%1】为好友被拒绝").arg(rs->friendName));
            break;
        case _add_friend_not_exists:
            QMessageBox::about(m_pFriendList, "提示", QString("添加【%1】为好友失败，不存在").arg(name));
            break;
        case _add_friend_offline:
            QMessageBox::about(m_pFriendList, "提示", QString("添加【%1】为好友失败，好友不在线").arg(name));
            break;
        default:
            break;
    }
}

// 处理所有接收到的数据
void CKernel::slot_dealData(char *data, int len, long lfrom)
{
    qDebug() << __func__;
    // 取出协议头
    PackType type = *(PackType*)data;

    // 根据协议头计算数组下标
    int index = type - _DEF_PROTOCOL_BASE - 1;

    // 判断数组下标是否在有效范围内
    if (index >= 0 && index < _DEF_PROTOCOL_COUNT) {
        // 根据数组下标取出函数地址
        PFUN pf = m_protocolToFun[index];
        // 调用函数
        if (pf) {
            (this->*pf)(data, len, lfrom);
        } else {
            qDebug() << "type2:" << type;
        }
    } else {
        qDebug() << "type1:" << type;
    }

    // 回收数据空间
    delete[] data;
    data = nullptr;
}

// 处理注册信息，发给服务端
void CKernel::slot_registerMessage(QString name, QString tel, QString password)
{
    qDebug() << __func__;
    // 1、打包
    _STRU_REGISTER_RQ rq;
    //strcpy_s(rq.name, sizeof(rq.name), name.toStdString().c_str());
    utf8ToGb2312(name, rq.name, sizeof(rq.name));
    strcpy_s(rq.tel, sizeof(rq.tel), tel.toStdString().c_str());
    strcpy_s(rq.password, sizeof(rq.password), password.toStdString().c_str());

    // 2、发给服务端
    m_pMediator->sendData((char*)&rq, sizeof(rq), 789);
}

// 处理登录信息，发给服务端
void CKernel::slot_loginMessage(QString tel, QString password)
{
    qDebug() << __func__;
    // 1、打包
    _STRU_LOGIN_RQ rq;
    strcpy_s(rq.tel, sizeof(rq.tel), tel.toStdString().c_str());
    strcpy_s(rq.password, sizeof(rq.password), password.toStdString().c_str());

    // 2、发给服务端
    m_pMediator->sendData((char*)&rq, sizeof(rq), 789);
}

// 显示跟当前好友的聊天窗口
void CKernel::slot_showChatDlg(int id)
{
    qDebug() << __func__;
    // 从map中找到窗口，并显示
    if (m_mapIdToChatdlg.count(id) > 0) {
        ChatDialog* chat = m_mapIdToChatdlg[id];
        chat->showNormal();
    }
}

// 处理聊天内容，发给服务端
void CKernel::slot_sendChatMessage(int friendId, QString content)
{
    qDebug() << __func__;
    // 1、打包
    _STRU_CHAT_RQ rq;
    rq.userId = m_id;
    rq.friendId = friendId;
    strcpy_s(rq.content, sizeof(rq.content), content.toStdString().c_str());

    // 2、发给服务端
    m_pMediator->sendData((char*)&rq, sizeof(rq), 56);
}

// 处理关闭程序的信号
void CKernel::slot_closeProcess()
{
    qDebug() << __func__;
    // 1、回收资源
    if (m_pMediator) {
        m_pMediator->closeNet();
        delete m_pMediator;
        m_pMediator = nullptr;
    }
    if (m_pFriendList) {
        m_pFriendList->hide();
        delete m_pFriendList;
        m_pFriendList = nullptr;
    }
    if (m_pLoginDlg) {
        m_pLoginDlg->hide();
        delete m_pLoginDlg;
        m_pLoginDlg = nullptr;
    }

    for (auto ite = m_mapIdToChatdlg.begin(); ite != m_mapIdToChatdlg.end();) {
        ChatDialog* chat = ite.value();
        if (chat) {
            chat->hide();
            delete chat;
            chat = nullptr;
        }
        // 无效节点从map中移除
        ite = m_mapIdToChatdlg.erase(ite);
    }

    // 2、退出进程
    exit(0);
}

// 处理退出程序的信号
void CKernel::slot_exitProcess()
{
    qDebug() << __func__;
    // 1、给服务端发送下线请求
    _STRU_OFFLINE_RQ rq;
    rq.userId = m_id;
    m_pMediator->sendData((char*)&rq, sizeof(rq), 78);

    // 2、回收资源，退出进程
    slot_closeProcess();
}

// TODO：通知kernel要添加好友
void CKernel::slot_addFriend()
{
    qDebug() << __func__;
    // 1、弹出输入窗口，提示用户输入好友昵称
    QString name = QInputDialog::getText(m_pFriendList,"添加好友","请输入好友昵称：");
    QString nameTmp = name;
    // 2、校验输入数据是否是空或者是全空格
    if (name.isEmpty()||nameTmp.remove("").isEmpty()) {
        QMessageBox::about(m_pFriendList, "提示", "不能输入空或者是全空格");
        return;
    }

    // 3、判断输入昵称是否是自己的昵称
    if (name==m_name) {
        QMessageBox::about(m_pFriendList, "提示", "不能添加自己为好友");
        return;
    }

    // 4、判断输入昵称是否是好友的昵称，弹窗提示用户
    for(auto ite = m_mapIdToUseritem.begin();ite!=m_mapIdToUseritem.end();ite++){
        useritem *form = ite.value();
        if(name==form->name()){
            QMessageBox::about(m_pFriendList,"添加好友","已经是好友了");
            return;
        }
    }

    // 5、给服务端发送添加好友请求
    _STRU_ADD_FRIEND_RQ rq;
    rq.userId=m_id;
    strcpy_s(rq.userName,sizeof(rq.userName),m_name.toStdString().c_str());
    utf8ToGb2312(name,rq.friendName,sizeof(rq.friendName));
    m_pMediator->sendData((char*)&rq,sizeof(rq),35);
}

// 字符串存储char*、QString、std::string
// char*可以直接给对象(QString、std::string)赋值
// std::string.c_str()=>char*
// QString.toStdString()=>std::string

// VS使用的GB2312，QT使用utf-8
// 转码在客户端完成
// GB2312用char*存储，utf-8使用QString
// 什么时候需要转码？
// 发给VS的时候，需要满足两个条件：可能涉及到中文、需要在VS是使用的数据





