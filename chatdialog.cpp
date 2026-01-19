#include "chatdialog.h"
#include "ui_chatdialog.h"
#include <QTime>

ChatDialog::ChatDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::ChatDialog)
{
    ui->setupUi(this);
}

ChatDialog::~ChatDialog()
{
    delete ui;
}

// 设置窗口信息
void ChatDialog::setDialogInfo(int id, QString name)
{
    m_id = id;
    m_name = name;

    // 设置窗口标题
    setWindowTitle(QString("与【%1】的聊天窗口").arg(m_name));
}

// 把聊天内容设置到窗口上
void ChatDialog::setChatMessage(QString content)
{
    ui->tb_chat->append(QString("【%1】 %2").arg(m_name).arg(QTime::currentTime().toString("hh:mm:ss")));
    ui->tb_chat->append(content);
}

// 显示好友不在线
void ChatDialog::setFriendOffline()
{
ui->tb_chat->append(QString("【%1】 %2 不在线").arg(m_name).arg(QTime::currentTime().toString("hh:mm:ss")));
}

void ChatDialog::on_pb_send_clicked()
{
    // 1、从控件上获取用户输入的纯文本
    QString content = ui->te_chat->toPlainText();

    // 2、校验用户输入的数据是否合法
    if (content.isEmpty() || content.remove(" ").isEmpty()) {
        ui->te_chat->setText("");
        return;
    }

    // 3、再获取带格式的内容
    content = ui->te_chat->toHtml();

    // 4、把编辑窗口清空
    ui->te_chat->setText("");

    // 5、把内容显示到浏览窗口上
    ui->tb_chat->append(QString("【我】 %1").arg(QTime::currentTime().toString("hh:mm:ss")));
    ui->tb_chat->append(content);

    // 6、把内容发给kernel
    Q_EMIT sig_sendChatMessage(m_id, content);
}

