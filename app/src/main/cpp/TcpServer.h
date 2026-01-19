#ifndef TCPSERVER_H
#define TCPSERVER_H

// 前置声明中介者接口
class IMediator;

// TcpServer类前置声明（供外部调用）
class TcpServer;

#ifdef __cplusplus
extern "C" {
#endif

// 创建TcpServer实例
TcpServer* createTcpServer();

// 销毁TcpServer实例
void destroyTcpServer(TcpServer* server);

// 初始化服务端（传入中介者）
bool tcpServerInit(TcpServer* server, IMediator* mediator);

// 释放服务端资源
void tcpServerUninit(TcpServer* server);

// 发送数据
bool tcpServerSendData(TcpServer* server, char* data, int len, long sock);

#ifdef __cplusplus
}
#endif

#endif // TCPSERVER_H