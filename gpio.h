#ifndef GPIO_H
#define GPIO_H

#include <QWidget>
#include <QPushButton>
namespace Ui {
class gpio;
}

class gpio : public QWidget
{
    Q_OBJECT

public:
    explicit gpio(QWidget *parent = 0);
    ~gpio();

private slots:
    void on_OpenGpio7_4_released();
    
    void on_CloseGpio7_4_released();
    
private:
    Ui::gpio *ui;

};

#endif // GPIO_H
