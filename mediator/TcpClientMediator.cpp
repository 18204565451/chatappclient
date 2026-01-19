#include "TcpClientMediator.h"
#include "../net/TcpClient.h"

TcpClientMediator::TcpClientMediator()
{
	m_pNet = new TcpClient(this);
}

TcpClientMediator::~TcpClientMediator()
{
	if (m_pNet) {
		m_pNet->unInitNet();
		delete m_pNet;
		m_pNet = nullptr;
	}
}

// 打开网络
bool TcpClientMediator::openNet()
{
	return m_pNet->initNet();
}

// 关闭网络
void TcpClientMediator::closeNet()
{
	m_pNet->unInitNet();
}

// 发送数据
bool TcpClientMediator::sendData(char* data, int len, long sendto)
{
	return m_pNet->sendData(data, len, sendto);
}

// 转发数据（把net层接收的数据转给处理类）
void TcpClientMediator::transmiteData(char* data, int len, long lfrom)
{
    // 把数据转给处理类
    Q_EMIT sig_dealData(data, len, lfrom);
}

// 信号和槽机制（QT特有的）——传输数据或者通知事件发生（发生在两个类之间）
// 1、两个类要直接或者间接继承自QObject，并且使用Q_OBJECT宏
// 2、在发送数据的类头文件中使用signals声明信号（返回值是void，参数就是要传输的数据），
//    不是函数不需要实现，在cpp中发送数据的地方使用Q_EMIT发送信号（写法和调用函数一样）
// 3、在接收数据的类头文件中使用private/protected/public slots声明槽函数，在cpp中实现函数（收到数据要做的事情）
// 4、在接收数据源的类的cpp里面，在发送对象new出来以后，绑定信号和槽函数







