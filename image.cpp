#include "image.h"
#include "ui_image.h"
#include <common/sample_comm.h>
#include <include/hi_comm_isp.h>
#include <include/mpi_isp.h>
#include <include/hi_type.h>

ISP_SHARPEN_ATTR_S S_sharpAttr;
ISP_EXPOSURE_ATTR_S S_AEAttr;
ISP_WB_ATTR_S S_RedBlueAttr;

VI_PIPE pipe = 0;

Image::Image(QWidget *parent) :
    QWidget(parent),
    ui(new Ui::Image)
{
    ui->setupUi(this);
}

Image::~Image()
{
    delete ui;
}


void Image::on_horizontalSlider_sharp_valueChanged(int value)
{
    HI_MPI_ISP_GetIspSharpenAttr(pipe,&S_sharpAttr);
    S_sharpAttr.bEnable = HI_TRUE;
    S_sharpAttr.u8SkinUmax = value;
    S_sharpAttr.u8SkinVmax = value;
    HI_MPI_ISP_SetIspSharpenAttr(pipe,&S_sharpAttr);
//    HI_MPI_ISP_GetIspSharpenAttr(pipe,&S_sharpAttr);
}

void Image::on_horizontalSlider_AE_valueChanged(int value)
{
    HI_MPI_ISP_GetExposureAttr(pipe,&S_AEAttr);
    S_AEAttr.stManual.u32ExpTime = value;

    double tmp = value;
    tmp = tmp*8.6461+0.5;
    if(tmp < 143800) tmp = 143800;
    S_AEAttr.stAuto.u32ExpValue = (HI_U32)tmp;

    HI_MPI_ISP_SetExposureAttr(pipe,&S_AEAttr);
}

void Image::on_horizontalSlider_RedGain_valueChanged(int value)
{
    HI_MPI_ISP_GetWBAttr(pipe,&S_RedBlueAttr);
    S_RedBlueAttr.stManual.u16Rgain = value;
    S_RedBlueAttr.enOpType = OP_TYPE_MANUAL;
    HI_MPI_ISP_SetWBAttr(pipe,&S_RedBlueAttr);
}

void Image::on_horizontalSlider_BlueGain_valueChanged(int value)
{
    HI_MPI_ISP_GetWBAttr(pipe,&S_RedBlueAttr);
    S_RedBlueAttr.stManual.u16Bgain = value;
    S_RedBlueAttr.enOpType = OP_TYPE_MANUAL;
    HI_MPI_ISP_SetWBAttr(pipe,&S_RedBlueAttr);
}
