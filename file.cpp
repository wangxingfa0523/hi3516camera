#include "file.h"
#include "ui_file.h"

#include <QSettings>
#include "QDebug"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <sys/un.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <linux/types.h>
#include <linux/netlink.h>
#include <errno.h>
#include <unistd.h>

#define TEST_INI "/opt/Test.ini"

file::file(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::file)
{
    ui->setupUi(this);
}

file::~file()
{
    delete ui;
}

void file::on_pushButton_released()
{
    //创建QSettings
    QSettings settings(TEST_INI,QSettings::IniFormat);
    settings.setValue("a",1);
    settings.setValue("b",2);
    settings.setValue("c",3);
    settings.setValue("d",4);
    settings.setValue("e",5);
    sync();
    qDebug() << "a=1" << "b=2";
}

void file::on_pushButton_2_released()
{
    int x,y,z,h,j;

    //打开文件
    QSettings fileTPL(TEST_INI,QSettings::IniFormat);
    x = fileTPL.value("a",QVariant(int())).toInt();
    y = fileTPL.value("b",QVariant(int())).toInt();
    z = fileTPL.value("c",QVariant(int())).toInt();
    h = fileTPL.value("d",QVariant(int())).toInt();
    j = fileTPL.value("e",QVariant(int())).toInt();
    sync();
    qDebug()<<"a"<<x<<"b"<<y<<"e"<<z<<"d"<<h<<"e"<<j;
}
