#include "gpio.h"
#include "ui_gpio.h"

gpio::gpio(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::gpio)
{
    ui->setupUi(this);
    system("himm 0x112F0054 0");
    system("himm 0x120D7400 0x10");
    system("himm 0x120D7240 0x00");
}

gpio::~gpio()
{
    delete ui;
}

void gpio::on_OpenGpio7_4_released()
{
    system("himm 0x112F0054 0");
    system("himm 0x120D7400 0x10");
    system("himm 0x120D7240 0x10");
}

void gpio::on_CloseGpio7_4_released()
{
    system("himm 0x112F0054 0");
    system("himm 0x120D7400 0x10");
    system("himm 0x120D7240 0x00");
}
