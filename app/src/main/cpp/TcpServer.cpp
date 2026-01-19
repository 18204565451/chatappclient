#include "TcpServer.h"
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <pthread.h>
#include <errno.h>
#include <android/log.h>
#include <map>
#include <vector>

// 定义Logcat日志宏（替换cout/printf）
#define LOG_TAG "TCP_SERVER"
#define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)

// TCP端口定义（必须在1-65535范围内）
#define _DEF_TCP_PORT 6789

// 类型适配（替换Windows特有类型）
typedef int SOCKET;
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1

// 声明中介者接口（解耦服务端与业务逻辑）
class IMediator {
public:
    virtual void transmiteData(char* data, int len, long sock) = 0;
};

// TcpServer类实现
class TcpServer {
public:
    TcpServer() : m_sock(INVALID_SOCKET), m_bRunning(false), m_pMediator(nullptr) {}
    ~TcpServer() { unInitNet(); }

    // 设置中介者（用于转发数据到业务层）
    void setMediator(IMediator* pMediator) {
        m_pMediator = pMediator;
    }

    // 初始化网络（创建Socket、绑定、监听、启动监听线程）
    bool initNet() {
        // 1. 创建TCP Socket
        m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (m_sock == INVALID_SOCKET) {
            LOGE("创建Socket失败，错误码：%d", errno);
            return false;
        }
        LOGD("创建Socket成功，fd：%d", m_sock);

        // 2. 设置Socket复用（避免端口占用）
        int opt = 1;
        setsockopt(m_sock, SOL_SOCKET, SO_REUSEADDR, (const void*)&opt, sizeof(opt));

        // 3. 绑定IP和端口
        sockaddr_in addrServer;
        addrServer.sin_family = AF_INET;
        addrServer.sin_port = htons(_DEF_TCP_PORT);          // 端口转换为网络字节序
        addrServer.sin_addr.s_addr = htonl(INADDR_ANY);      // 监听所有网卡

        int ret = bind(m_sock, (sockaddr*)&addrServer, sizeof(addrServer));
        if (ret == SOCKET_ERROR) {
            LOGE("绑定端口失败，错误码：%d", errno);
            close(m_sock);
            m_sock = INVALID_SOCKET;
            return false;
        }
        LOGD("绑定端口%d成功", _DEF_TCP_PORT);

        // 4. 开始监听
        ret = listen(m_sock, 10); // 最大等待连接数10
        if (ret == SOCKET_ERROR) {
            LOGE("监听失败，错误码：%d", errno);
            close(m_sock);
            m_sock = INVALID_SOCKET;
            return false;
        }
        LOGD("开始监听端口%d...", _DEF_TCP_PORT);

        // 5. 启动接收连接的线程
        m_bRunning = true;
        pthread_t acceptTid;
        ret = pthread_create(&acceptTid, nullptr, acceptThread, this);
        if (ret != 0) {
            LOGE("创建监听线程失败，错误码：%d", ret);
            m_bRunning = false;
            close(m_sock);
            m_sock = INVALID_SOCKET;
            return false;
        }
        m_listThread.push_back(acceptTid);
        LOGD("监听线程启动成功，线程ID：%ld", acceptTid);

        return true;
    }

    // 释放网络资源
    void unInitNet() {
        LOGD("开始释放网络资源...");
        // 1. 停止线程运行
        m_bRunning = false;

        // 2. 等待所有线程退出
        for (pthread_t tid : m_listThread) {
            pthread_join(tid, nullptr);
            LOGD("线程%ld已退出", tid);
        }
        m_listThread.clear();

        // 3. 关闭所有客户端Socket
        for (auto& pair : m_mapThreadIdToSocket) {
            if (pair.second != INVALID_SOCKET) {
                close(pair.second);
                LOGD("客户端Socket%d已关闭", pair.second);
                pair.second = INVALID_SOCKET;
            }
        }
        m_mapThreadIdToSocket.clear();

        // 4. 关闭服务端Socket
        if (m_sock != INVALID_SOCKET) {
            close(m_sock);
            LOGD("服务端Socket%d已关闭", m_sock);
            m_sock = INVALID_SOCKET;
        }

        LOGD("网络资源释放完成");
    }

    // 发送数据（先发送长度，再发送内容，解决粘包问题）
    bool sendData(char* data, int len, long sendSock) {
        if (!data || len <= 0 || sendSock == INVALID_SOCKET) {
            LOGE("发送数据参数错误：data=%p, len=%d, sock=%ld", data, len, sendSock);
            return false;
        }

        // 第一步：发送数据长度（4字节int）
        int nSend = send((SOCKET)sendSock, (char*)&len, sizeof(int), 0);
        if (nSend == SOCKET_ERROR) {
            LOGE("发送长度失败，Socket=%ld，错误码：%d", sendSock, errno);
            return false;
        }

        // 第二步：发送实际数据
        int totalSend = 0;
        while (totalSend < len) {
            nSend = send((SOCKET)sendSock, data + totalSend, len - totalSend, 0);
            if (nSend == SOCKET_ERROR) {
                LOGE("发送数据失败，Socket=%ld，错误码：%d", sendSock, errno);
                return false;
            }
            totalSend += nSend;
        }

        LOGD("发送数据成功：Socket=%ld，长度=%d，内容=%.*s", sendSock, len, len, data);
        return true;
    }

private:
    // 接收连接的线程函数（静态函数，适配pthread）
    static void* acceptThread(void* lpVoid) {
        TcpServer* pThis = (TcpServer*)lpVoid;
        sockaddr_in addrClient;
        socklen_t addrClientSize = sizeof(addrClient);

        while (pThis->m_bRunning) {
            // 阻塞等待客户端连接
            SOCKET clientSock = accept(pThis->m_sock, (sockaddr*)&addrClient, &addrClientSize);
            if (clientSock == INVALID_SOCKET) {
                if (pThis->m_bRunning) { // 非主动停止时打印错误
                    LOGE("接收连接失败，错误码：%d", errno);
                }
                break;
            }

            // 打印客户端信息
            LOGD("客户端已连接：IP=%s，Port=%d，Socket=%d",
                 inet_ntoa(addrClient.sin_addr),
                 ntohs(addrClient.sin_port),
                 clientSock);

            // 创建接收客户端数据的线程
            pthread_t recvTid;
            int ret = pthread_create(&recvTid, nullptr, recvThread, pThis);
            if (ret != 0) {
                LOGE("创建接收线程失败，错误码：%d", ret);
                close(clientSock);
                continue;
            }

            // 保存线程和Socket映射
            pThis->m_listThread.push_back(recvTid);
            pThis->m_mapThreadIdToSocket[recvTid] = clientSock;
            LOGD("客户端接收线程启动成功：线程ID=%ld，Socket=%d", recvTid, clientSock);
        }

        return nullptr;
    }

    // 接收客户端数据的线程函数
    static void* recvThread(void* lpVoid) {
        TcpServer* pThis = (TcpServer*)lpVoid;
        pThis->recvData();
        return nullptr;
    }

    // 接收数据核心逻辑
    void recvData() {
        // 获取当前线程ID和对应的客户端Socket
        pthread_t tid = pthread_self();
        SOCKET clientSock = INVALID_SOCKET;
        auto it = m_mapThreadIdToSocket.find(tid);
        if (it != m_mapThreadIdToSocket.end()) {
            clientSock = it->second;
        }

        if (clientSock == INVALID_SOCKET) {
            LOGE("接收数据失败：未找到线程%ld对应的Socket", tid);
            return;
        }
        LOGD("开始接收客户端Socket%d的数据...", clientSock);

        int nRecv = 0;
        int packSize = 0;    // 数据包总长度
        int offset = 0;      // 已接收数据偏移量
        char* packData = nullptr;

        while (m_bRunning) {
            // 第一步：接收数据包长度（4字节int）
            nRecv = recv(clientSock, (char*)&packSize, sizeof(int), 0);
            if (nRecv <= 0) {
                if (nRecv == 0) {
                    LOGD("客户端Socket%d主动断开连接", clientSock);
                } else {
                    LOGE("接收数据包长度失败，Socket=%d，错误码：%d", clientSock, errno);
                }
                break;
            }

            // 校验数据包长度（防止恶意数据）
            if (packSize <= 0 || packSize > 1024 * 1024) { // 限制最大1MB
                LOGE("非法数据包长度：%d，Socket=%d", packSize, clientSock);
                break;
            }

            // 第二步：接收数据包内容
            packData = new char[packSize];
            offset = 0;
            while (offset < packSize && m_bRunning) {
                nRecv = recv(clientSock, packData + offset, packSize - offset, 0);
                if (nRecv <= 0) {
                    if (nRecv == 0) {
                        LOGD("客户端Socket%d主动断开连接", clientSock);
                    } else {
                        LOGE("接收数据包内容失败，Socket=%d，错误码：%d", clientSock, errno);
                    }
                    delete[] packData;
                    packData = nullptr;
                    break;
                }
                offset += nRecv;
            }

            // 数据接收完成，转发给业务层
            if (packData && m_pMediator) {
                LOGD("接收数据成功：Socket=%d，长度=%d，内容=%.*s", clientSock, packSize, packSize, packData);
                m_pMediator->transmiteData(packData, packSize, clientSock);
                delete[] packData;
                packData = nullptr;
            }
        }

        // 清理当前线程的Socket
        if (clientSock != INVALID_SOCKET) {
            close(clientSock);
            LOGD("客户端Socket%d已关闭（接收线程退出）", clientSock);
            m_mapThreadIdToSocket.erase(tid);
        }
    }

private:
    SOCKET m_sock;                          // 服务端Socket
    bool m_bRunning;                        // 线程运行标志
    IMediator* m_pMediator;                 // 业务层中介者
    std::vector<pthread_t> m_listThread;    // 线程ID列表
    std::map<pthread_t, SOCKET> m_mapThreadIdToSocket; // 线程ID→客户端Socket映射
};

// 对外暴露的接口封装（方便JNI调用）
extern "C" {
TcpServer* createTcpServer() {
    return new TcpServer();
}

void destroyTcpServer(TcpServer* server) {
    if (server) {
        delete server;
    }
}

bool tcpServerInit(TcpServer* server, IMediator* mediator) {
    if (!server) return false;
    server->setMediator(mediator);
    return server->initNet();
}

void tcpServerUninit(TcpServer* server) {
    if (server) {
        server->unInitNet();
    }
}

bool tcpServerSendData(TcpServer* server, char* data, int len, long sock) {
    if (!server) return false;
    return server->sendData(data, len, sock);
}
}