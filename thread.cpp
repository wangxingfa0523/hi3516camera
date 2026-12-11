#include "thread.h"
#include "ui_thread.h"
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



static int init_hotplug_sock(void)
{
    struct sockaddr_nl snl;
    const int buffersize = 16 * 1024 * 1024;
    int retval;

    memset(&snl, 0x00, sizeof(struct sockaddr_nl));
    snl.nl_family = AF_NETLINK;
    snl.nl_pid = getpid();
    snl.nl_groups = 1;
    int hotplug_sock = socket(PF_NETLINK, SOCK_DGRAM, NETLINK_KOBJECT_UEVENT);
    if (hotplug_sock == -1) {
        printf("error getting socket: %s", strerror(errno));
        return -1;
    }

    /* set receive buffersize */
    setsockopt(hotplug_sock, SOL_SOCKET, SO_RCVBUFFORCE, &buffersize, sizeof(buffersize));
    retval = bind(hotplug_sock, (struct sockaddr *) &snl, sizeof(struct sockaddr_nl));
    if (retval < 0) {
        printf("bind failed: %s", strerror(errno));
        close(hotplug_sock);
        hotplug_sock = -1;
        return -1;
    }
    return hotplug_sock;
}



Thread::Thread(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Thread)
{
    ui->setupUi(this);
    sdthread = new WorkerThreadSD(this);
    movethread = new WorkerThreadMove(this);

    connect(ui->Udisk,SIGNAL(released()),this,SLOT(on_Udisk_released()));
    connect(ui->keyMove,SIGNAL(released()),this,SLOT(on_keyMove_released()));

    connect(movethread,SIGNAL(resultReadyMove(QString)),this,SLOT(handleResultMove(QString)));
    connect(sdthread,SIGNAL(resultReadySD(QString)),this,SLOT(handleResultSD(QString)));
}


void WorkerThreadSD::handle_sock(int hotplug_sock)
{
    char buf[2048] = {0};
    recv(hotplug_sock,buf,sizeof(buf),0);

    QString result = buf;
    memset(buf,0,2048);

    while (result.contains("add")||result.contains("remove"))
    {
        if(result.contains("add"))
        {
            if(result.contains("sda1")){
                system("mount /dev/sda1 /opt/SD");
                sync();
            }
            else if(result.contains("sdb1")){
                system("mount /dev/sdb1 /opt/SD");
                sync();
            }
            else if(result.contains("sdc1")){
                system("mount /dev/sdc1 /opt/SD");
                sync();
            }
        }
        else if(result.contains("remove"))
        {
            if(result.contains("sda1")){
                system("umount /dev/sda1");
                sync();
            }
            else if(result.contains("sdb1")){
                system("umount /dev/sdb1");
                sync();
            }
            else if(result.contains("sdc1")){
                system("umount /dev/sdc1");
                sync();
            }
        }
    }
}


Thread::~Thread()
{
    delete ui;
}

void Thread::on_Udisk_released()
{
    if(!sdthread->isRunning())
        sdthread->start();
}

void Thread::on_keyMove_released()
{
    if(!movethread->isRunning())
        movethread->start();
}

void Thread::handleResultMove()
{
    static int i = 1;
    ui->keyMove->move(i*10,i*10);
    i++;
    if(i >= 45)
    {
        i = 0;
    }
}

void Thread::handleResultSD(const QString &result)
{
    qDebug()<<result<<endl;
}

void WorkerThreadSD::run()
{
    QString a = "sd thread is ok";
    int htSok = init_hotplug_sock();
    while (1) {
        //handle sock
        handle_sock(htSok);
        sleep(3);
        emit resultReadySD(a);
    }
}

void WorkerThreadMove::run()
{
    QString b = "move thread is ok";
    while(1){
        emit resultReadyMove(b);
        sleep(3);
    }
}
