#ifndef IMAGE_H
#define IMAGE_H

#include <QWidget>

namespace Ui {
class Image;
}

class Image : public QWidget
{
    Q_OBJECT

public:
    explicit Image(QWidget *parent = 0);
    ~Image();

private slots:

    void on_horizontalSlider_sharp_valueChanged(int value);

    void on_horizontalSlider_AE_valueChanged(int value);

    void on_horizontalSlider_RedGain_valueChanged(int value);

    void on_horizontalSlider_BlueGain_valueChanged(int value);

private:
    Ui::Image *ui;
};

#endif // IMAGE_H
