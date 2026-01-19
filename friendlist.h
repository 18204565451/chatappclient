#ifndef FRIENDLIST_H
#define FRIENDLIST_H

#include "useritem.h"
#include <QMenu>
#include <QDialog>
#include <QVBoxLayout>
#include <QCloseEvent>

QT_BEGIN_NAMESPACE
namespace Ui { class FriendList; }
QT_END_NAMESPACE

class FriendList : public QDialog
{
    Q_OBJECT
signals:
    // 通知kernel退出程序
    void sig_exitProcess();
    // 通知kernel要添加好友
    void sig_addFriend();
public:
    FriendList(QWidget *parent = nullptr);
    ~FriendList();

    // 重写父类的关闭窗口事件
    void closeEvent(QCloseEvent * event);

    // 把好友添加到列表上
    void addFriend(useritem* item);

    // 设置自己的信息
    void setInfo(QString name, QString feeling, int iconId);
private slots:
    void on_pb_menu_clicked();

    // 点击菜单项的槽函数
    void slot_triggered(QAction *action);
private:
    Ui::FriendList *ui;
    // 定义垂直布局的层
    QVBoxLayout* m_pLayout;
    // 定义菜单栏
    QMenu* m_pMenu;
};
#endif // FRIENDLIST_H
