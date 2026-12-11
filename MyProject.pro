QT += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = MyProject
TEMPLATE = app

# The SDK root contains common/, include/ and lib/ for the target board.
isEmpty(HISI_SDK_ROOT): HISI_SDK_ROOT = $$PWD/sdk
!exists($$HISI_SDK_ROOT/common/sample_comm.h): error("Set HISI_SDK_ROOT to the board SDK directory containing common/sample_comm.h")
!exists($$HISI_SDK_ROOT/include/hi_common.h): error("SDK header include/hi_common.h is missing")
!exists($$HISI_SDK_ROOT/lib/libmpi.so):!exists($$HISI_SDK_ROOT/lib/libmpi.a): error("SDK library libmpi is missing from lib/")

INCLUDEPATH += $$HISI_SDK_ROOT $$HISI_SDK_ROOT/include $$HISI_SDK_ROOT/common

QMAKE_CFLAGS += -DSENSOR0_TYPE=GALAXYCORE_GC2053_MIPI_2M_30FPS_10BIT
QMAKE_CFLAGS += -DSENSOR1_TYPE=GALAXYCORE_GC2053_MIPI_2M_30FPS_10BIT

SOURCES += \
    main.cpp \
    file.cpp \
    form.cpp \
    gpio.cpp \
    image.cpp \
    mainwindow.cpp \
    serial.cpp \
    socket.cpp \
    thread.cpp

SOURCES += \
    $$HISI_SDK_ROOT/common/loadbmp.c \
    $$HISI_SDK_ROOT/common/sample_comm_isp.c \
    $$HISI_SDK_ROOT/common/sample_comm_region.c \
    $$HISI_SDK_ROOT/common/sample_comm_sys.c \
    $$HISI_SDK_ROOT/common/sample_comm_vdec.c \
    $$HISI_SDK_ROOT/common/sample_comm_venc.c \
    $$HISI_SDK_ROOT/common/sample_comm_vi.c \
    $$HISI_SDK_ROOT/common/sample_comm_vo.c \
    $$HISI_SDK_ROOT/common/sample_comm_vpss.c

HEADERS += \
    file.h \
    form.h \
    gpio.h \
    image.h \
    mainwindow.h \
    serial.h \
    socket.h \
    thread.h

FORMS += \
    file.ui \
    form.ui \
    gpio.ui \
    image.ui \
    mainwindow.ui \
    serial.ui \
    socket.ui \
    thread.ui

LIBS += -L$$quote($$HISI_SDK_ROOT/lib) -ltde -lmpi -lupvqe -ldnvqe\
               -lhdmi -l_hiae -lsns_imx327  -lsns_gc2053 -lsns_ov12870 -lsns_imx307 -lsns_mn34220\
             -l_hiawb -l_hiawb_natura -lhi_cipher -l_hidehaze -l_hidrc -lsns_imx458\
             -lhifisheyecalibrate -l_hildci -lhive_AEC -lhive_AGC -lhive_ANR -lhive_common -lhive_EQ -lhive_HPF\
             -lhive_record -lhive_RES -lisp -live -lmd -lsns_imx335 -lsns_sc4210 -lsns_imx327_2l\
             -lmpi -lnnie  -l_hicalcflicker -lsns_os05a -lsns_imx307_2l -lsns_os08a10 -lsns_os04b10\
             -lsecurec -lsns_imx415 \
             -ltde -lupvqe -lVoiceEngine
