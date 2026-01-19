#include "friendlist.h"
#include "ui_friendlist.h"
#include <QMessageBox>
#include <QDebug>

FriendList::FriendList(QWidget *parent)
    : QDialog(parent)
    , ui(new Ui::FriendList)
{
    ui->setupUi(this);

    // new一个垂直布局的层对象
    m_pLayout = new QVBoxLayout;
    // 设置小控件间的间隙
    m_pLayout->setSpacing(3);
    // 设置小控件和大控件的间隙
    m_pLayout->setContentsMargins(0, 0, 0, 0);
    // 把层添加到大的控件上
    ui->wdg_list->setLayout(m_pLayout);

    // new一个菜单的对象
    m_pMenu = new QMenu(this);
    // 添加菜单项
    m_pMenu->addAction("添加好友");
    m_pMenu->addAction("系统设置");
    // 绑定点击菜单的信号和槽函数
    connect(m_pMenu, &QMenu::triggered,
            this, &FriendList::slot_triggered);
}

FriendList::~FriendList()
{
    delete ui;
}

void FriendList::closeEvent(QCloseEvent *event)
{
    // 忽略用户操作（不忽略，会继续走父类的关闭函数，用户点击什么按钮都会关闭程序）
    event->ignore();
    // 弹出询问窗口，是否确认关闭
    if (QMessageBox::Yes == QMessageBox::question(this, "提示", "是否确认关闭？")) {
        Q_EMIT sig_exitProcess();
    }
}

// 把好友添加到列表上
void FriendList::addFriend(useritem *item)
{
    m_pLayout->addWidget(item);
}

// 设置自己的信息
void FriendList::setInfo(QString name, QString feeling, int iconId)
{
    ui->lb_name->setText(name);
    ui->le_feeling->setText(feeling);
    QString path = QString(":/tx/%1.png").arg(iconId);
    QIcon icon = QIcon(path);
    ui->pb_icon->setIcon(icon);
}

// 在点击位置向上显示菜单栏
void FriendList::on_pb_menu_clicked()
{
    // 获取鼠标点击位置
    QPoint point = QCursor::pos();

    // 获取菜单项的绝对大小
    QSize size = m_pMenu->sizeHint();

    // 在点击位置显示菜单项
    m_pMenu->exec(QPoint(point.x(), point.y() - size.height()));
}

// 点击菜单项的槽函数
void FriendList::slot_triggered(QAction *action)
{
    if ("添加好友" == action->text()) {
        // 通知kernel要添加好友
        Q_EMIT sig_addFriend();
    } else {
        qDebug() << "系统设置";
    }
}

