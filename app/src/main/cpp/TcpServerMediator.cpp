#include "TcpServerMediator.h"
#include "../net/TcpServer.h"
#include "../CKernel.h"

TcpServerMediator::TcpServerMediator()
{
    m_pNet = new TcpServer(this);
}

TcpServerMediator::~TcpServerMediator()
{
    if (m_pNet) {
        m_pNet->unInitNet();
        delete m_pNet;
        m_pNet = nullptr;
    }
}

// 打开网络
bool TcpServerMediator::openNet()
{
    return m_pNet->initNet();
}

// 关闭网络
void TcpServerMediator::closeNet()
{
    m_pNet->unInitNet();
}

// 发送数据
bool TcpServerMediator::sendData(char* data, int len, long sendto)
{
    return m_pNet->sendData(data, len, sendto);
}

// 转发数据（把net层接收的数据转给处理类）
void TcpServerMediator::transmiteData(char* data, int len, long lfrom)
{
    // 把数据传给kernel
    CKernel::pKernel->dealData(data, len, lfrom);
}