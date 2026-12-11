#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <gpio.h>
#include <serial.h>
#include <socket.h>
#include <file.h>
#include <thread.h>
#include <thread>
#include <image.h>

#include <QPushButton>

namespace Ui {
class MainWindow;
}

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = 0);
    ~MainWindow();

private slots:
    void on_GPIOPutton_released();

    void on_SocketPutton_released();

    void on_FilePutton_released();

    void on_SerialPutton_released();

    void on_ThreadPutton_released();

    void on_ImagePutton_released();

private:
    Ui::MainWindow *ui;

};

#endif // MAINWINDOW_H
