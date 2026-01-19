#pragma once
#include "INet.h"

class TcpClient : public INet {
public:
	TcpClient(IMediator* p);
	~TcpClient();

	// 初始化网络
	bool initNet();

	// 关闭网络
	void unInitNet();

	// 发送数据（data发送的数据内容，len是数据长度，sendto代表发给谁）
	// UDP协议由IP地址决定发给谁，IP是ulong类型
	// TCP协议由SOCKET决定数据发给谁，SOCKET是uint
	bool sendData(char* data, int len, long sendto);

	// 接收数据
	void recvData();

	// 接收数据的线程
	static unsigned __stdcall recvThread(void* lpVoid);
private:
	SOCKET m_sock;
	bool m_bRunning;
	HANDLE m_handle;
};