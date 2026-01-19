#include "logindialog.h"
#include "ui_logindialog.h"
#include <QMessageBox>

LoginDialog::LoginDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LoginDialog)
{
    ui->setupUi(this);
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

void LoginDialog::closeEvent(QCloseEvent *event)
{
    // 通知kernel关闭程序
    Q_EMIT sig_closeProcess();
}

void LoginDialog::on_pb_clear_register_clicked()
{
    ui->le_name_register->setText("");
    ui->le_password_register->setText("");
    ui->le_tel_register->setText("");
}


void LoginDialog::on_pb_commit_register_clicked()
{
    // 1、从控件上获取用户输入的数据
    QString name = ui->le_name_register->text();
    QString tel = ui->le_tel_register->text();
    QString pass = ui->le_password_register->text();
    QString nameTmp = name;
    QString telTmp = tel;
    QString passTmp = pass;

    // 2、校验数据合法性
    // 2.1、判断是否是空或者是全空格（移除全部空格之后判断字符串是否为空）
    if(name.isEmpty() || tel.isEmpty() || pass.isEmpty() ||
       nameTmp.remove(" ").isEmpty() || telTmp.remove(" ").isEmpty() || passTmp.remove(" ").isEmpty()) {
        QMessageBox::about(this, "提示", "输入内容不能为空或者是全空格");
        return;
    }

    // 2.2、判断字符串长度是否符合规则（密码：长度8-15，电话号码：必须11，昵称：长度不能超过20）
    if(name.length() > 20 || tel.length() != 11 || pass.length() > 15 || pass.length() < 3) {
        QMessageBox::about(this, "提示", "输入内容长度不符合要求");
        return;
    }

    // 2.3、内容是否符合规则（密码：只允许字母、数字、下划线，昵称：只允许字母、数字、下划线，电话号码：全是数字）——正则表达式

    // 3、把数据发给kernel
    Q_EMIT sig_registerMessage(name, tel, pass);
}


void LoginDialog::on_pb_clear_clicked()
{
    ui->le_password->setText("");
    ui->le_tel->setText("");
}


void LoginDialog::on_pb_commit_clicked()
{
    // 1、从控件上获取用户输入的数据
    QString tel = ui->le_tel->text();
    QString pass = ui->le_password->text();
    QString telTmp = tel;
    QString passTmp = pass;

    // 2、校验数据合法性
    // 2.1、判断是否是空或者是全空格（移除全部空格之后判断字符串是否为空）
    if(tel.isEmpty() || pass.isEmpty() || telTmp.remove(" ").isEmpty() || passTmp.remove(" ").isEmpty()) {
        QMessageBox::about(this, "提示", "输入内容不能为空或者是全空格");
        return;
    }

    // 2.2、判断字符串长度是否符合规则（密码：长度8-15，电话号码：必须11）
    if(tel.length() != 11 || pass.length() > 15 || pass.length() < 8) {
        QMessageBox::about(this, "提示", "输入内容长度不符合要求");
        return;
    }

    // 2.3、内容是否符合规则（密码：只允许字母、数字、下划线，电话号码：全是数字）——正则表达式

    // 3、通过信号把数据发给kernel
    Q_EMIT sig_loginMessage(tel, pass);
}

