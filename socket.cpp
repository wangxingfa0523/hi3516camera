#include "socket.h"
#include "ui_socket.h"
#include <QMessageBox>

socket::socket(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::socket)
{
    ui->setupUi(this);
    udpSocket = new QUdpSocket(this);
    udpSocket->bind(QHostAddress::Any,50053);
    connect(udpSocket,SIGNAL(readyRead()),this,SLOT(readData()));
    ui->SendMsgLine->setText("3516 udp test!");
}

socket::~socket()
{
    delete ui;
    delete udpSocket;
}

void socket::on_SendMsg_released()
{
    QString sendbuf = ui->SendMsgLine->text();
    const QString IP = QString::fromLatin1(qgetenv("HI3516_UDP_PEER"));
    if (QHostAddress(IP).isNull()) {
        QMessageBox::warning(this, tr("UDP"), tr("Set HI3516_UDP_PEER to the receiver IP address."));
        return;
    }
    QString port = "5555";
    sendMsgToServer(sendbuf,IP,port);
}

void socket::on_Clear_released()
{
    ui->RecMsgLine->clear();
}

void socket::readData()
{
    while(udpSocket->hasPendingDatagrams()){
        QByteArray datagram;
        datagram.resize(udpSocket->pendingDatagramSize());
        udpSocket->readDatagram(datagram.data(),datagram.size());
        qDebug() << "data:" << datagram;
        ui->RecMsgLine->setText(datagram);
    }
}

void socket::sendMsgToServer(const QString Smsg, const QString Sip, const QString Sport)
{
    QByteArray sendgram = Smsg.toLatin1();
    udpSocket->writeDatagram(sendgram,QHostAddress(Sip),Sport.toInt());
}
