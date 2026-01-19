#pragma once
#include <QObject>

class INet;
class IMediator : public QObject {
    Q_OBJECT
signals:
    // 把数据转给处理类
    void sig_dealData(char* data, int len, long lfrom);
public:
    IMediator();
    virtual ~IMediator();

	// 打开网络
	virtual bool openNet() = 0;

	// 关闭网络
	virtual void closeNet() = 0;

	// 发送数据
	virtual bool sendData(char* data, int len, long sendto) = 0;

	// 转发数据（把net层接收的数据转给处理类）
	virtual void transmiteData(char* data, int len, long lfrom) = 0;
protected:
	INet* m_pNet;
};
