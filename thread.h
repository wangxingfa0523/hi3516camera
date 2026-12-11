#ifndef THREAD_H
#define THREAD_H

#include <QWidget>
#include <QThread>
#include <QDebug>
#include <QPushButton>

namespace Ui {
class Thread;
}

class WorkerThreadSD;
class WorkerThreadMove;

class Thread : public QWidget
{
    Q_OBJECT

public:
    explicit Thread(QWidget *parent = 0);
    ~Thread();

private slots:
    void on_Udisk_released();

    void on_keyMove_released();

    void handleResultMove();

    void handleResultSD(const QString &result);

private:
    Ui::Thread *ui;
    WorkerThreadSD *sdthread;
    WorkerThreadMove *movethread;
};




/* 新建一个WorkerThread类继承于QThread */
class WorkerThreadSD : public QThread
{
    /* 用到信号槽即需要此宏定义 */
    Q_OBJECT

public:
    WorkerThreadSD(QWidget *parent = nullptr) {
        Q_UNUSED(parent);
    }

    /* 重写run方法，继承QThread的类，只有run方法是在新的线程里 */
    void run();
    void handle_sock(int hotplug_sock);

signals:
    /* 声明一个信号，译结果准确好的信号 */
    void resultReadySD(const QString &s);
};

/* 新建一个WorkerThread类继承于QThread */
class WorkerThreadMove : public QThread
{
    /* 用到信号槽即需要此宏定义 */
    Q_OBJECT

public:
    WorkerThreadMove(QWidget *parent = nullptr) {
        Q_UNUSED(parent);
    }

    /* 重写run方法，继承QThread的类，只有run方法是在新的线程里 */
    void run();

signals:
    /* 声明一个信号，译结果准确好的信号 */
    void resultReadyMove(const QString &s);
};



#endif // THREAD_H
