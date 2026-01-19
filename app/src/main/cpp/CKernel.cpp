#include "CKernel.h"

CKernel* CKernel::pKernel = nullptr;
CKernel::CKernel()
{
    pKernel = this;
    cout << __func__ << endl;
    m_pMediator = new TcpServerMediator;
}

CKernel::~CKernel()
{
    cout << __func__ << endl;
    closeServer();
}

// 协议头数组初始化
void CKernel::initProtocol()
{
    cout << __func__ << endl;
    // 数组初始化成全0
    memset(m_protocolToFun, 0, sizeof(m_protocolToFun));

    // 绑定协议头和处理函数
    m_protocolToFun[_DEF_REGISTER_RQ	- _DEF_PROTOCOL_BASE - 1] = &CKernel::dealRegisterRq;
    m_protocolToFun[_DEF_LOGIN_RQ		- _DEF_PROTOCOL_BASE - 1] = &CKernel::dealLoginRq;
    m_protocolToFun[_DEF_CHAT_RQ		- _DEF_PROTOCOL_BASE - 1] = &CKernel::dealChatRq;
    m_protocolToFun[_DEF_OFFLINE_RQ		- _DEF_PROTOCOL_BASE - 1] = &CKernel::dealOfflineRq;
    m_protocolToFun[_DEF_ADD_FRIEND_RQ	- _DEF_PROTOCOL_BASE - 1] = &CKernel::dealAddFriendRq;
    m_protocolToFun[_DEF_ADD_FRIEND_RS  - _DEF_PROTOCOL_BASE - 1] = &CKernel::dealAddFriendRs;
}

// 打开服务器
bool CKernel::startServer()
{
    cout << __func__ << endl;
    initProtocol();
    // 打开网络
    if (!m_pMediator->openNet()) {
        cout << "打开网络失败" << endl;
        return false;
    }
    // 连接数据库
    char ip[] = "127.0.0.1";
    char userName[] = "root";
    char pass[] = "lzm708521";
    char db[] = "20240720im";
    if (!m_sql.ConnectMySql(ip, userName, pass, db)) {
        cout << "数据库连接失败" << endl;
        return false;
    }
}

// 关闭服务器
void CKernel::closeServer()
{
    cout << __func__ << endl;
    // 关闭网络
    if (m_pMediator) {
        m_pMediator->closeNet();
        delete m_pMediator;
        m_pMediator = nullptr;
    }
    // 断开数据库连接
    m_sql.DisConnect();
}

// 处理所有接收到的数据
void CKernel::dealData(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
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
            cout << "type2:" << type << endl;
        }
    } else {
        cout << "type1:" << type << endl;
    }

    // 回收数据空间
    delete[] data;
    data = nullptr;
}

// 处理注册请求
void CKernel::dealRegisterRq(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
    // 1、把data转换成_STRU_REGISTER_RQ
    _STRU_REGISTER_RQ* rq = (_STRU_REGISTER_RQ*)data;
    // 2、校验参数合法性（规则和客户端一致）
    // 3、从数据库，根据昵称查询昵称
    list<string> listRes;
    char sqlBuf[1024] = "";
    sprintf(sqlBuf, "select name from t_user where name = '%s';", rq->name);
    if (!m_sql.SelectMySql(sqlBuf, 1, listRes)) {
        // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
        cout << "查询数据库失败：" << sqlBuf << endl;
        return;
    }
    // 4、判断查询结果是否为空
    _STRU_REGISTER_RS rs;
    if (0 != listRes.size()) {
        // 5、查询结果不为空，说明昵称已经被注册，注册失败_register_name_exists
        rs.result = _register_name_exists;
    } else {
        // 6、查询结果为空，从数据库，根据电话号码查询电话号码
        sprintf(sqlBuf, "select tel from t_user where tel = '%s';", rq->tel);
        if (!m_sql.SelectMySql(sqlBuf, 1, listRes)) {
            // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
            cout << "查询数据库失败：" << sqlBuf << endl;
            return;
        }
        // 7、判断查询结果是否为空
        if (0 != listRes.size()) {
            // 8、查询结果不为空，说明电话号码已经被注册，注册失败_register_tel_exists
            rs.result = _register_tel_exists;
        } else {
            // 9、把注册信息写入数据库
            sprintf(sqlBuf, "insert into t_user (name, tel, password, feeling, iconid) values ('%s', '%s', '%s', '不会写代码呀', 5);",
                    rq->name, rq->tel, rq->password);
            if (!m_sql.UpdateMySql(sqlBuf)) {
                cout << "更新数据库失败：" << sqlBuf << endl;
                return;
            }
            // 10、注册成功
            rs.result = _register_success;
        }
    }
    // 不管结果如何，都要给客户端回复注册结果
    m_pMediator->sendData((char*)& rs, sizeof(rs), lfrom);
}

// TODO:处理登录请求
void CKernel::dealLoginRq(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
    // 1、拆包
    _STRU_LOGIN_RQ* rq = (_STRU_LOGIN_RQ*)data;

    // 3、从数据库，根据电话号码查询密码和id
    list<string> lstStr;
    char sqlBuf[2048] = "";
    sprintf_s(sqlBuf, "select pass,id from t_user where tel ='%s';", rq->tel);
    if (!m_sql.SelectMySql(sqlBuf, 2, lstStr)) {
        // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
        cout << "查询数据库失败：" << sqlBuf << endl;
        return;
    }

    // 4、判断查询结果是否为空
    _STRU_LOGIN_RS rs;
    if (lstStr.size()==0) {
        // 5、如果查询结果为空，说明电话号码没有被注册过，登录失败_login_tel_not_exists
        rs.result = _login_tel_not_exists;
    } else {
        // 6、从查询结果中取出密码
        string pass = lstStr.front();
        lstStr.pop_front();
        // 从查询结果中取出用户id
        int id = stoi(lstStr.front());
        lstStr.pop_front();
        // 7、比较查询到的密码和输入的密码是否一致
        if (pass==rq->password) {
            // 登录成功
            rs.result = _login_success;
            rs.id = id;
            // 不管结果如何，给客户端回复登录结果
            m_pMediator->sendData((char*)&rs, sizeof(rs),lfrom);
            // 保存登录用户的socket
            m_mapIdToSocket[id] = lfrom;
            // 查询自己的信息以及好友的信息
            getInfo(id);
            return;
        } else {
            // 登录失败，密码错误
            rs.result = _login_password_error;
        }
    }
    // 不管结果如何，给客户端回复登录结果
    m_pMediator->sendData((char*)&rs, sizeof(rs), lfrom);
}

// 查询自己以及好友的信息
void CKernel::getInfo(int userId)
{
    cout << __func__ << endl;
    // 1、根据自己的id查询自己的信息
    _STRU_FRIEND_INFO userInfo;
    getInfoById(userId, &userInfo);

    // 2、把自己的信息发回给客户端
    if (m_mapIdToSocket.count(userId) > 0) {
        m_pMediator->sendData((char*)&userInfo, sizeof(userInfo), m_mapIdToSocket[userId]);
    }

    // 3、根据自己的id查询好友的id列表
    list<string> listRes;
    char sqlBuf[1024] = "";
    sprintf(sqlBuf, "select idB from t_friend where idA = %d;", userId);
    if (!m_sql.SelectMySql(sqlBuf, 1, listRes)) {
        // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
        cout << "查询数据库失败：" << sqlBuf << endl;
        return;
    }

    // 4、遍历好友的id列表
    int friendId = 0;
    _STRU_FRIEND_INFO friendIfo;
    while (listRes.size() > 0) {
        // 5、取出好友id
        friendId = stoi(listRes.front());
        listRes.pop_front();

        // 6、根据好友的id查询好友的信息
        getInfoById(friendId, &friendIfo);

        // 7、把好友的信息发回给客户端
        if (m_mapIdToSocket.count(userId) > 0) {
            m_pMediator->sendData((char*)&friendIfo, sizeof(friendIfo), m_mapIdToSocket[userId]);
        }

        // 8、通知在线好友，自己的上线了（实际上就是把自己的信息发给好友）
        if (m_mapIdToSocket.count(friendId) > 0) {
            m_pMediator->sendData((char*)&userInfo, sizeof(userInfo), m_mapIdToSocket[friendId]);
        }
    }
}

// 根据id查询信息  4
void CKernel::getInfoById(int id, _STRU_FRIEND_INFO* info)
{
    cout << __func__ << endl;
    info->friendId = id;
    // 判断用户是否在线
    if (m_mapIdToSocket.count(id) > 0) {
        info->status = _status_online;
    } else {
        info->status = _status_offline;
    }

    // 从数据库查询昵称、签名和头像id
    list<string> listRes;
    char sqlBuf[1024] = "";
    sprintf(sqlBuf, "select name, feeling, iconid from t_user where id = %d;", id);
    if (!m_sql.SelectMySql(sqlBuf, 3, listRes)) {
        // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
        cout << "查询数据库失败：" << sqlBuf << endl;
        return;
    }

    if (3 == listRes.size()) {
        // 取出昵称
        string name = listRes.front();
        listRes.pop_front();
        strcpy_s(info->name, sizeof(info->name), name.c_str());

        // 取出签名
        string feeling = listRes.front();
        listRes.pop_front();
        strcpy_s(info->feeling, sizeof(info->feeling), feeling.c_str());

        // 取出头像id
        int iconId = stoi(listRes.front());
        listRes.pop_front();
        info->iconId = iconId;
    }
}

// 处理聊天请求
void CKernel::dealChatRq(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
    // 1、把data转换成_STRU_CHAT_RQ
    _STRU_CHAT_RQ* rq = (_STRU_CHAT_RQ*)data;

    // 2、判断好友是否在线
    if (m_mapIdToSocket.count(rq->friendId) > 0) {
        // 3、好友在线，就转发聊天请求
        m_pMediator->sendData(data, len, m_mapIdToSocket[rq->friendId]);
    } else {
        // 4、好友不在线，发送失败，给客户端回一个结果
        // 实际软件：如果好友不在线，应该把聊天记录保存在数据库中，等好友上线再转发给他，转发完以后再从数据库中删除
        // 聊天记录保存在数据库中：实际上跟文件保存、以及历史聊天记录保存
        _STRU_CHAT_RS rs;
        rs.result = _send_fail;
        rs.friendId = rq->friendId;
        m_pMediator->sendData((char*)&rs, sizeof(rs), lfrom);
    }
}

// 处理下线请求
void CKernel::dealOfflineRq(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
    // 1、把data转换成_STRU_CHAT_RQ
    _STRU_OFFLINE_RQ* rq = (_STRU_OFFLINE_RQ*)data;

    // 2、根据用户id查询好友id列表
    list<string> listRes;
    char sqlBuf[1024] = "";
    sprintf(sqlBuf, "select idB from t_friend where idA = %d;", rq->userId);
    if (!m_sql.SelectMySql(sqlBuf, 1, listRes)) {
        // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
        cout << "查询数据库失败：" << sqlBuf << endl;
        return;
    }

    // 3、遍历查询结果
    int friendId = 0;
    while (listRes.size() > 0) {
        // 4、取出好友id
        friendId = stoi(listRes.front());
        listRes.pop_front();

        // 5、判断好友是否在线
        if (m_mapIdToSocket.count(friendId) > 0) {
            // 6、如果好友在线，就转发下线请求给好友
            m_pMediator->sendData(data, len, m_mapIdToSocket[friendId]);
        }
    }

    // 7、关闭套接字，把自己从map中移除
    if (m_mapIdToSocket.count(rq->userId) > 0) {
        closesocket(m_mapIdToSocket[rq->userId]);
        m_mapIdToSocket.erase(rq->userId);
    }
}

// 处理添加好友请求   4
void CKernel::dealAddFriendRq(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
    // 1、把data转换成_STRU_CHAT_RQ
    _STRU_ADD_FRIEND_RQ* rq = (_STRU_ADD_FRIEND_RQ*)data;

    // 2、根据好友昵称查询好友id
    list<string> listRes;
    char sqlBuf[1024] = "";
    sprintf(sqlBuf, "select id from t_user where name = '%s';", rq->friendName);
    if (!m_sql.SelectMySql(sqlBuf, 1, listRes)) {
        // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
        cout << "查询数据库失败：" << sqlBuf << endl;
        return;
    }

    // 3、判断查询结果是否为空
    if (0 == listRes.size()) {
        // 4、查询结果为空，添加失败，_add_friend_not_exists
        _STRU_ADD_FRIEND_RS rs;
        rs.result = _add_friend_not_exists;
        strcpy_s(rs.friendName, sizeof(rs.friendName), rq->friendName);

        // 把添加结果发回给客户端
        m_pMediator->sendData((char*)&rs, sizeof(rs), lfrom);
    } else {
        // 5、取出好友id
        int friendId = stoi(listRes.front());
        listRes.pop_front();

        // 6、判断好友是否在线
        if(m_mapIdToSocket.count(friendId) > 0) {
            // 7、在线，转发请求给好友
            m_pMediator->sendData(data, len, m_mapIdToSocket[friendId]);
        } else {
            // 8、不在线，添加好友失败，_add_friend_offline
            _STRU_ADD_FRIEND_RS rs;
            rs.result = _add_friend_offline;
            rs.friendId = friendId;
            strcpy_s(rs.friendName, sizeof(rs.friendName), rq->friendName);

            // 把添加结果发回给客户端
            m_pMediator->sendData((char*)&rs, sizeof(rs), lfrom);
        }
    }
}

// TODO:处理添加好友回复
void CKernel::dealAddFriendRs(char* data, int len, long lfrom)
{
    cout << __func__ << endl;
    // 1、拆包
    _STRU_ADD_FRIEND_RS* rs = (_STRU_ADD_FRIEND_RS*)data;

    // 2、判断添加好友结果是否成功
    if (rs->result== _add_friend_success) {
        // 3、把好友关系写入数据库，双向存储
        list<string> lstStr;
        char sqlBuf[1024] = "";
        sprintf_s(sqlBuf, "insert into t_friend values (%d,%d)", rs->friendId, rs->userId);
        if (!m_sql.UpdateMySql(sqlBuf)) {
            // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
            cout << "插入数据库失败：" << sqlBuf << endl;
            return;
        }
        sprintf_s(sqlBuf, "insert into t_friend values (%d,%d)", rs->userId, rs->friendId);
        if (!m_sql.UpdateMySql(sqlBuf)) {
            // 数据库查询失败只有两个原因：1、数据库没连接；1、sql语句写错了，语法错误
            cout << "插入数据库失败：" << sqlBuf << endl;
            return;
        }

        // 4、更新双端好友列表
        getInfo(rs->friendId);
    }

    // 5、转发添加结果给A客户端
    if (m_mapIdToSocket.count(rs->friendId) > 0) {
        m_pMediator->sendData(data, len, m_mapIdToSocket[rs->friendId]);
    }
}