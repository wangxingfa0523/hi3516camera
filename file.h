#ifndef FILE_H
#define FILE_H

#include <QWidget>


namespace Ui {
class file;
}

class file : public QWidget
{
    Q_OBJECT

public:
    explicit file(QWidget *parent = 0);
    ~file();

private slots:
    void on_pushButton_released();

    void on_pushButton_2_released();

private:
    Ui::file *ui;
};

#endif // FILE_H
