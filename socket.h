#ifndef SOCKET_H
#define SOCKET_H

#include <QWidget>
#include <QUdpSocket>
#include <QDebug>
#include <QPushButton>

namespace Ui {
class socket;
}

class socket : public QWidget
{
    Q_OBJECT

public:
    explicit socket(QWidget *parent = 0);
    ~socket();
    void sendMsgToServer(const QString Smsg,const QString Sip,const QString Sport);

private slots:
    void on_SendMsg_released();
    void on_Clear_released();
    void readData();

private:
    Ui::socket *ui;
    QUdpSocket *udpSocket;
};

#endif // SOCKET_H
