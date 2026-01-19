#ifndef USERITEM_H
#define USERITEM_H

#include <QWidget>

namespace Ui {
class useritem;
}

class useritem : public QWidget
{
    Q_OBJECT
signals:
    // 通知kernel显示跟当前好友的聊天窗口
    void sig_showChatDlg(int id);
public:
    explicit useritem(QWidget *parent = nullptr);
    ~useritem();
    // 保存并设置好友的信息
    void setFriendInfo(int id, QString name, QString feeling, int iconId, int status);
    // 设置好友的状态为下线状态
    void setFriendOffline();

    const QString &name() const;

private slots:
    void on_pb_icon_clicked();

private:
    Ui::useritem *ui;
    int m_id;
    QString m_name;
    QString m_feeling;
    int m_iconId;
    int m_status;
};

#endif // USERITEM_H
