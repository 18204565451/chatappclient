#include "useritem.h"
#include "ui_useritem.h"
#include "net/def.h"
#include <QBitmap>

useritem::useritem(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::useritem)
{
    ui->setupUi(this);
}

useritem::~useritem()
{
    delete ui;
}

// 保存并设置好友的信息
void useritem::setFriendInfo(int id, QString name, QString feeling, int iconId, int status)
{
    // 保存好友的信息
    m_id = id;
    m_name = name;
    m_feeling = feeling;
    m_iconId = iconId;
    m_status = status;

    // 设置好友的信息到控件上
    ui->lb_name->setText(m_name);
    ui->lb_feeling->setText(m_feeling);
    // 拼接头像文件路径
    QString path = QString(":/tx/%1.png").arg(m_iconId);
    if (_status_online == m_status) {
        // 在线，头像亮显
        QIcon icon = QIcon(path);
        ui->pb_icon->setIcon(icon);
    } else {
        // 不在线，头像暗显
        QBitmap bp;
        bp.load(path);
        ui->pb_icon->setIcon(bp);
    }
}

// 设置好友的状态为下线状态
void useritem::setFriendOffline()
{
    // 状态改成下线
    m_status = _status_offline;
    // 头像变暗
    QString path = QString(":/tx/%1.png").arg(m_iconId);
    QBitmap bp;
    bp.load(path);
    ui->pb_icon->setIcon(bp);
    // 立即重绘
    repaint();
}

void useritem::on_pb_icon_clicked()
{
    // 通知kernel显示跟当前好友的聊天窗口
    Q_EMIT sig_showChatDlg(m_id);
}

const QString &useritem::name() const
{
    return m_name;
}

