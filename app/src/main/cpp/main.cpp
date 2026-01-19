#include <iostream>
#include <windows.h>
#include "CKernel.h"

using namespace std;

int main()
{
    CKernel kernel;
    if (!kernel.startServer()) {
        cout << "开启服务器失败" << endl;
        return 1;
    }

    while (true) {
        Sleep(5000);
        cout << "server is running" << endl;
    }

    return 0;
}

// 基于TCP协议的聊天系统IM

// 从用户角度功能：
// 注册（昵称、电话号、密码）
// 登录（电话号、密码）
// 显示好友列表（显示好友的昵称、头像、签名）
// 聊天
// 添加好友（通过昵称添加好友）
// 下线

// 面向对象编程：
// 客户端QT
// ui类
// 核心处理类（处理接收到的数据、组装要发送的数据）
// 中介者类
// 网络类（接收数据、发送数据、初始化网络、关闭网络）

// 服务端VS
// 数据库类（服务端和数据库交互）
// 核心处理类（处理接收到的数据、组装要发送的数据）
// 中介者类
// 网络类（接收数据、发送数据、初始化网络、关闭网络）

// 网络类（UDP和TCP都支持）—— C++多态
// INet父类（纯虚）
// UDP子类
// TcpServer子类
// TcpClient子类

// 两个类之间相互传输数据
// 两个类之间互相new对象（INet和IMediator）
// 被调用函数定义成静态的（所有相关的类成员变量和函数都需要是静态的）
// qt里面可以使用信号和槽机制
// 定义静态指针，指向已经new出来的对象


// 数据库：
// 用户表t_user：用户id（int）、昵称、电话号码、密码、签名、头像id
// 好友关系表t_friend：用户idA、用户idB（双向存储，采用空间换时间的方式提升查找速度）//
// Created by 86182 on 2026/1/19.
//
