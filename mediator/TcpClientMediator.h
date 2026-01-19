#pragma once
#include "IMediator.h"

class TcpClientMediator : public IMediator {
    Q_OBJECT
public:
	TcpClientMediator();
	~TcpClientMediator();

	// 打开网络
	bool openNet();

	// 关闭网络
	void closeNet();

	// 发送数据
	bool sendData(char* data, int len, long sendto);

	// 转发数据（把net层接收的数据转给处理类）
	void transmiteData(char* data, int len, long lfrom);

};
