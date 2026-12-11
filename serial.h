#ifndef SERIAL_H
#define SERIAL_H

#include <QWidget>

namespace Ui {
class serial;
}

class serial : public QWidget
{
    Q_OBJECT

public:
    explicit serial(QWidget *parent = 0);
    ~serial();

private slots:
    void on_pushButtonOpen_released();

    void on_pushButtonSend_released();

    void on_pushButtonClear_released();

private:
    Ui::serial *ui;
};

#endif // SERIAL_H
