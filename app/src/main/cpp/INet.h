#pragma once
#include <Winsock2.h>
#include <iostream>
#include <process.h>

using namespace std;

#pragma comment(lib, "Ws2_32.lib")

// 先声明有这个类，可以使用这个类定义变量，一会就会编译到这个类了
class IMediator;
class INet {
public:
    INet() {}
    virtual ~INet() {}

    // 初始化网络
    virtual bool initNet() = 0;

    // 关闭网络
    virtual void unInitNet() = 0;

    // 发送数据（data发送的数据内容，len是数据长度，sendto代表发给谁）
    // UDP协议由IP地址决定发给谁，IP是ulong类型
    // TCP协议由SOCKET决定数据发给谁，SOCKET是uint
    virtual bool sendData(char* data, int len, long sendto) = 0;

    // 接收数据
    virtual void recvData() = 0;
protected:
    IMediator* m_pMediator;
};