#include "TcpClient.h"
#include "def.h"
#include "../mediator/TcpClientMediator.h"

TcpClient::TcpClient(IMediator* p):m_sock(INVALID_SOCKET), m_bRunning(true), m_handle(nullptr)
{
	m_pMediator = p;
}

TcpClient::~TcpClient()
{
}

// 初始化网络：加载库、创建套接字、连接服务端、创建接收数据的线程
bool TcpClient::initNet()
{
	// 1、加载库
	DWORD version = MAKEWORD(2, 2);
	WSADATA data = {};
	int err = WSAStartup(version, &data);
	if (0 != err) {
		cout << "WSAStartup error" << endl;
		return false;
	}

	if (2 != LOBYTE(data.wVersion) || 2 != HIBYTE(data.wVersion)) {
		cout << "WSAStartup version error" << endl;
		return false;
	} else {
		cout << "WSAStartup success" << endl;
	}

	// 2、创建套接字
	m_sock = socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
	if (INVALID_SOCKET == m_sock) {
		cout << "socket error" << WSAGetLastError() << endl;
		return false;
	} else {
		cout << "socket success" << endl;
	}

	// 3、连接服务端
	sockaddr_in addrServer;
	addrServer.sin_family = AF_INET;
	// 魔鬼数字：定义宏
	addrServer.sin_port = htons(_DEF_TCP_PORT);
	addrServer.sin_addr.S_un.S_addr = inet_addr(_DEF_TCP_SERVER_IP);
	err = connect(m_sock, (sockaddr*)& addrServer, sizeof(addrServer));
	if (SOCKET_ERROR == err) {
		cout << "connect error" << WSAGetLastError() << endl;
		return false;
	} else {
		cout << "connect success" << endl;
	}

    // 4、TODO:创建接收数据的线程
    m_handle = (HANDLE)_beginthreadex(nullptr,0,&recvThread,this,0,nullptr);

	return true;
}

// 接收数据的线程函数（接收数据——调用recvData()）
unsigned __stdcall TcpClient::recvThread(void* lpVoid)
{
	TcpClient* pThis = (TcpClient*)lpVoid;
	pThis->recvData();
	return 1;
}

// 关闭网络：回收线程资源、关闭套接字、卸载库
void TcpClient::unInitNet()
{
	// 1、回收线程资源（创建线程的时候，操作系统会给线程分配3个资源：线程id、句柄、内核对象）
	// 创建线程的时候，线程是引用计数器是2，结束线程工作就会-1，关闭句柄会-1
	m_bRunning = false;
	if (m_handle) {
		if (WAIT_TIMEOUT == WaitForSingleObject(m_handle, 500)) {
			TerminateThread(m_handle, -1);
		}
		CloseHandle(m_handle);
		m_handle = nullptr;
	}

	// 2、关闭套接字
	if (m_sock && INVALID_SOCKET != m_sock) {
		closesocket(m_sock);
	}

	// 3、卸载库
	WSACleanup();
}

// TODO:发送数据（data发送的数据内容，len是数据长度，sendto代表发给谁）
bool TcpClient::sendData(char* data, int len, long sendto)
{
	// 1、判断参数有效性
    if(!data||len<=0){
        cout<<"error"<<endl;
        return false;
    }

	// 2、先发包大小len
    if(SOCKET_ERROR == send(m_sock,(char*)&len,sizeof(int),0)){
        return false;
    }

	// 3、发包内容data
    if(SOCKET_ERROR==send(m_sock,data,len,0)){
        return false;
    }

	return true;
}

// TODO:接收数据
void TcpClient::recvData()
{
    // 实际接收到的数据大小
    int nRecvNum =0;
    // 包大小
    int packSize = 0;
    // 记录在一个包中累计接收到的数据量
    int offset = 0;
	while (m_bRunning) {
		// 先接收包大小
        nRecvNum = recv(m_sock,(char*)&packSize,sizeof(int),0);
        if (nRecvNum>0) {
			// new空间
            char* pack = new char[packSize];
			// 接收一个包内容
            while (packSize>0) {
                nRecvNum = recv(m_sock,pack+offset,packSize,0);
                if (nRecvNum>0) {
                    // 接收一次数据成功
                    packSize-=nRecvNum;
                    offset+=nRecvNum;
				}else {
					cout << "recv error2" << WSAGetLastError() << endl;
					break;
				}
			}
			// 一个数据包接收完成，把数据发给中介者类
            m_pMediator->transmiteData(pack,nRecvNum,m_sock);
            // 累计计数清零
            offset = 0;
		} else {
			cout << "recv error1" << WSAGetLastError() << endl;
			break;
		}
	}
}
