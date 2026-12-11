#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>

#include "common/sample_comm.h"

#include <QWSServer>

HI_S32 SAMPLE_VIO_ViOnlineVpssOnlineRoute(HI_U32 u32VoIntfType)
{
//1. 返回值
    HI_S32             s32Ret = HI_SUCCESS;
//2. VI相关变量
    //MIPI设备1 → VI设备1 → VI Pipe 0 → VI Channel 0
                     //MipiDev            //MIPI接收设备号
    HI_S32             s32ViCnt       = 1;//表示当前使用一路 VI，也就是只使用一个摄像头
    VI_DEV             ViDev          = 1;//VI物理设备号
    VI_PIPE            ViPipe         = 0;//VI处理管线编号,使用第0号VI Pipe,Pipe主要完成 ISP图像处理、像素格式转换、图像输出等工作。
    VI_CHN             ViChn          = 0;//VI输出通道编号,使用第0号通道,VI最终从这个通道输出图像
    HI_S32             s32WorkSnsId   = 0;//表示操作stViConfig.astViInfo[0]这一组摄像头配置信息
    SAMPLE_VI_CONFIG_S stViConfig; //用于保存完整的VI配置:Sensor类型；MIPI设备；I2C总线；VI设备；VI Pipe；VI通道； WDR模式； 像素格式；压缩格式。
//3. 图像尺寸和VB变量
    SIZE_S             stSize;//保存实际宽度和高度stSize.u32Width,stSize.u32Height,1920×1080
    VB_CONFIG_S        stVbConf;//VB公共内存池配置
    PIC_SIZE_E         enPicSize;//保存枚举形式的图像尺寸,PIC_1080P,PIC_4K,PIC_720P
    HI_U32             u32BlkSize;//保存单个VB块需要的字节数
//4. VO相关变量
    VO_CHN             VoChn          = 0; //使用VO第0号通道
    SAMPLE_VO_CONFIG_S stVoConfig; //保存VO完整配置:VO设备；VO Layer；HDMI或者BT1120；输出分辨率；显示通道数量。
//5.公共图像属性
    WDR_MODE_E         enWDRMode      = WDR_MODE_NONE;//没有开启WDR
    DYNAMIC_RANGE_E    enDynamicRange = DYNAMIC_RANGE_SDR8;//8位SDR
    PIXEL_FORMAT_E     enPixFormat    = PIXEL_FORMAT_YVU_SEMIPLANAR_420;//YVU420SP
    VIDEO_FORMAT_E     enVideoFormat  = VIDEO_FORMAT_LINEAR;//线性格式
    COMPRESS_MODE_E    enCompressMode = COMPRESS_MODE_NONE;//不压缩
    VI_VPSS_MODE_E     enMastPipeMode = VI_ONLINE_VPSS_ONLINE;//表示主Pipe和VPSS使用Online连接模式
//6. VPSS变量-----Group负责接收输入图像，Channel负责输出不同规格的图像。
    VPSS_GRP           VpssGrp        = 0;//使用VPSS第0组。
    VPSS_GRP_ATTR_S    stVpssGrpAttr;
    VPSS_CHN           VpssChn        = VPSS_CHN0;
    HI_BOOL            abChnEnable[VPSS_MAX_PHY_CHN_NUM]; //记录哪些VPSS通道需要启动
    VPSS_CHN_ATTR_S    astVpssChnAttr[VPSS_MAX_PHY_CHN_NUM];//保存每个VPSS通道的输出属性:宽度；高度；像素格式；帧率；压缩方式；镜像；翻转；深度。
//    VPSS Group
//     ├─ Channel 0 //VpssChn = VPSS_CHN0,
//     ├─ Channel 1
//     ├─ Channel 2
//     └─ Channel 3
//    本程序只使用第0号VPSS物理通道。这个通道同时绑定给：VENC通道0;VO通道0。


    VENC_CHN           VencChn[1]  = {0}; //定义一个只有一个元素的数组：VencChn[0] = 0;也就是只启动VENC通道0
    PAYLOAD_TYPE_E     enType      = PT_H265;//使用H.265编码
    SAMPLE_RC_E        enRcMode    = SAMPLE_RC_CBR;//使用固定码率控制CBR
    HI_U32             u32Profile  = 0;//编码Profile编号
    HI_BOOL            bRcnRefShareBuf = HI_FALSE;//不启用重建帧和参考帧共享缓冲区
    VENC_GOP_ATTR_S    stGopAttr; //保存GOP结构,GOP是相邻I帧之间的一组图像I P P P P P I P P P...

    /*config vi*/
    SAMPLE_COMM_VI_GetSensorInfo(&stViConfig);//获取默认Sensor配置:Sensor型号；Sensor类型； Sensor时钟；MIPI Lane；默认VI设备；默认Pipe；默认通道。
    stViConfig.s32WorkingViNum                                   = s32ViCnt; //配置工作摄像头数量
    stViConfig.as32WorkingViId[0]                                = 0; //设置工作的VI配置编号
    stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.MipiDev         = ViDev;//MIPI设备号 = 1
    stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.s32BusId        = ViDev;//Sensor控制总线号 = 1,s32BusId一般表示Sensor连接的I2C或者SPI总线编号
    stViConfig.astViInfo[s32WorkSnsId].stDevInfo.ViDev           = ViDev;//设置物理VI设备号为1
    stViConfig.astViInfo[s32WorkSnsId].stDevInfo.enWDRMode       = enWDRMode;//配置WDR,使用普通线性模式
    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.enMastPipeMode = enMastPipeMode;//配置VI和VPSS的工作方式
    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[0]       = ViPipe;//配置Pipe,启用Pipe 0
    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[1]       = -1;//不启用Pipe 1
    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[2]       = -1;//不启用Pipe 2
    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[3]       = -1;//不启用Pipe 3
    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.ViChn           = ViChn;//配置VI通道输出,VI通道0输出
    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enPixFormat     = enPixFormat;
    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enDynamicRange  = enDynamicRange;
    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enVideoFormat   = enVideoFormat;
    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enCompressMode  = enCompressMode;

    /*get picture size*/
    // 获得Sensor图像尺寸
    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.enSnsType, &enPicSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("get picture size by sensor failed!\n");
        return s32Ret;
    }
    // 把分辨率枚举转成宽高
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enPicSize, &stSize);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("get picture size failed!\n");
        return s32Ret;
    }

    /*config vb*/
    //配置VB内存池
    memset_s(&stVbConf, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));//把VB配置结构体清零
    stVbConf.u32MaxPoolCnt              = 2;//然后设置公共内存池数量为2
//    为什么需要两个池？
//    Pool 0：存放YUV图像；
//    Pool 1：存放Sensor RAW图像。
    u32BlkSize = COMMON_GetPicBufferSize(stSize.u32Width,
                                         stSize.u32Height,
                                         SAMPLE_PIXEL_FORMAT,
                                         DATA_BITWIDTH_8,
                                         COMPRESS_MODE_SEG,
                                         DEFAULT_ALIGN);
    stVbConf.astCommPool[0].u64BlkSize  = u32BlkSize;////保存单个VB块需要的字节数
    stVbConf.astCommPool[0].u32BlkCnt   = 10;//表示Pool 0中有10个VB块，每个块可以保存一帧对应规格的图像。

    u32BlkSize = VI_GetRawBufferSize(stSize.u32Width,
                                     stSize.u32Height,
                                     PIXEL_FORMAT_RGB_BAYER_16BPP,//表示每个Bayer像素按16位空间存储
                                     COMPRESS_MODE_NONE,
                                     DEFAULT_ALIGN);
    stVbConf.astCommPool[1].u64BlkSize  = u32BlkSize;
    stVbConf.astCommPool[1].u32BlkCnt   = 4;//RAW池有4块
    //初始化系统和VB
    s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("system init failed with %d!\n", s32Ret);
        return s32Ret;
    }

    /*start vi*/
//启动VI
    s32Ret = SAMPLE_COMM_VI_StartVi(&stViConfig);
//    启动Sensor；
//    配置并启动MIPI接收；
//    创建VI设备；
//    绑定VI设备和Pipe；
//    创建VI Pipe；
//    启动Pipe；
//    配置VI通道；
//    启用VI通道；
//    初始化并运行ISP。
//    成功后，摄像头图像就进入VI模块。
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("start vi failed.s32Ret:0x%x !\n", s32Ret);

    }

    /*config vpss*/
//    配置VPSS Group
    memset_s(&stVpssGrpAttr, sizeof(VPSS_GRP_ATTR_S), 0, sizeof(VPSS_GRP_ATTR_S));
    stVpssGrpAttr.stFrameRate.s32SrcFrameRate    = -1; //输入帧率
    stVpssGrpAttr.stFrameRate.s32DstFrameRate    = -1; //输出帧率
    stVpssGrpAttr.enDynamicRange                 = DYNAMIC_RANGE_SDR8;//动态范围
    stVpssGrpAttr.enPixelFormat                  = enPixFormat; //像素格式
    stVpssGrpAttr.u32MaxW                        = stSize.u32Width;//VPSS最大处理尺寸
    stVpssGrpAttr.u32MaxH                        = stSize.u32Height;
    stVpssGrpAttr.bNrEn                          = HI_TRUE; //开启降噪
    stVpssGrpAttr.stNrAttr.enCompressMode        = COMPRESS_MODE_FRAME; //降噪图像压缩
    stVpssGrpAttr.stNrAttr.enNrMotionMode        = NR_MOTION_MODE_NORMAL; //运动模式
//配置VPSS通道0
    astVpssChnAttr[VpssChn].u32Width                    = stSize.u32Width;//VPSS通道0输出尺寸
    astVpssChnAttr[VpssChn].u32Height                   = stSize.u32Height;
    astVpssChnAttr[VpssChn].enChnMode                   = VPSS_CHN_MODE_USER;//用户指定通道模式
    astVpssChnAttr[VpssChn].enCompressMode              = enCompressMode;//输出格式 不压缩
    astVpssChnAttr[VpssChn].enDynamicRange              = enDynamicRange;//8位SDR
    astVpssChnAttr[VpssChn].enVideoFormat               = enVideoFormat; //线性存储
    astVpssChnAttr[VpssChn].enPixelFormat               = enPixFormat; //YVU420SP
    astVpssChnAttr[VpssChn].stFrameRate.s32SrcFrameRate = 30; //输入帧率30 fps
    astVpssChnAttr[VpssChn].stFrameRate.s32DstFrameRate = 30; //输出帧率30 fps
    astVpssChnAttr[VpssChn].u32Depth                    = 0; //通道深度
    astVpssChnAttr[VpssChn].bMirror                     = HI_FALSE; //镜像
    astVpssChnAttr[VpssChn].bFlip                       = HI_FALSE; //翻转
    astVpssChnAttr[VpssChn].stAspectRatio.enMode        = ASPECT_RATIO_NONE; //宽高比

    /*start vpss*/
    //启动VPSS
    memset_s(abChnEnable,sizeof(abChnEnable),0,sizeof(abChnEnable));
    abChnEnable[0] = HI_TRUE;
    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, abChnEnable, &stVpssGrpAttr, astVpssChnAttr);
//    创建VPSS Group 0；
//    设置VPSS通道0属性；
//    启用VPSS通道0；
//    启动VPSS Group 0。
    if(HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("start vpss group failed. s32Ret: 0x%x !\n", s32Ret);
    }

    /*config venc */
    stGopAttr.enGopMode  = VENC_GOPMODE_SMARTP; //配置SmartP模式
    stGopAttr.stSmartP.s32BgQpDelta  = 7;
    stGopAttr.stSmartP.s32ViQpDelta  = 2;
    stGopAttr.stSmartP.u32BgInterval = 1200;
    s32Ret = SAMPLE_COMM_VENC_Start(VencChn[0], enType, enPicSize, enRcMode, u32Profile,bRcnRefShareBuf, &stGopAttr);
//    传入参数表示：
//    启动VENC通道0
//    编码格式H.265
//    分辨率和Sensor一致
//    码率控制CBR
//    Profile为0
//    不共享重建参考缓冲区
//    使用SmartP GOP

//    这个函数内部通常完成:获取默认编码参数；
//    配置宽高；
//    配置码率；
//    配置帧率；
//    配置GOP；
//    创建VENC通道；
//    启动接收图像。
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("start venc failed. s32Ret: 0x%x !\n", s32Ret);
    }
//绑定VPSS和VENC------ VPSS Group 0 Channel 0 → VENC Channel 0
    s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(VpssGrp, VpssChn, VencChn[0]);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc bind Vpss failed. s32Ret: 0x%x !n", s32Ret);
    }

    /*config vo*/
//  获取默认VO配置
    SAMPLE_COMM_VO_GetDefConfig(&stVoConfig);
//    VO设备；
//    Video Layer；
//    输出接口；
//    输出时序；
//    背景色；
//    显示布局。
    stVoConfig.enDstDynamicRange = enDynamicRange; //设置动态范围,输出为SDR8，与VPSS输出保持一致。
    if (1 == u32VoIntfType)//选择BT1120或者HDMI
    {
        stVoConfig.enVoIntfType = VO_INTF_BT1120;
        stVoConfig.enIntfSync   = VO_OUTPUT_1080P25;
    }
    else
    {
        stVoConfig.enVoIntfType = VO_INTF_HDMI;
    }
    stVoConfig.enPicSize = enPicSize;//VO显示图像尺寸和Sensor分辨率一致

    /*start vo*/
    s32Ret = SAMPLE_COMM_VO_StartVO(&stVoConfig);
//    设置VO设备属性；
//    启用VO设备；
//    设置Video Layer属性；
//    绑定Layer和VO设备；
//    启用Video Layer；
//    设置VO通道属性；
//    启用VO通道；
//    如果是HDMI，启动HDMI输出。启动成功后，VO已经准备好接收图像。
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("start vo failed. s32Ret: 0x%x !\n", s32Ret);

    }

    /*vpss bind vo*/
//    绑定VPSS和VO ,VPSS Group 0 Channel 0 → VO设备中的Channel 0
    s32Ret = SAMPLE_COMM_VPSS_Bind_VO(VpssGrp, VpssChn, stVoConfig.VoDev, VoChn);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("vo bind vpss failed. s32Ret: 0x%x !\n", s32Ret);

    }

//    s32Ret = SAMPLE_COMM_VENC_StartGetStream(VencChn, sizeof(VencChn)/sizeof(VENC_CHN));
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("Get venc stream failed!\n");
//    }

//    PAUSE();

//    SAMPLE_COMM_VENC_StopGetStream();

//EXIT6:
//    SAMPLE_COMM_VPSS_UnBind_VO(VpssGrp, VpssChn, stVoConfig.VoDev, VoChn);
//EXIT5:
//    SAMPLE_COMM_VO_StopVO(&stVoConfig);
//EXIT4:
//    SAMPLE_COMM_VPSS_UnBind_VENC(VpssGrp, VpssChn, VencChn[0]);
//EXIT3:
//    SAMPLE_COMM_VENC_Stop(VencChn[0]);
//EXIT2:
//    SAMPLE_COMM_VPSS_Stop(VpssGrp, abChnEnable);
//EXIT1:
//    SAMPLE_COMM_VI_StopVi(&stViConfig);
//EXIT:
//    SAMPLE_COMM_SYS_Exit();
    return s32Ret;
}

//HI_S32 SAMPLE_VIO_ViOnlineVpssOnlineRoute(HI_U32 u32VoIntfType)
//{
//    HI_S32             s32Ret = HI_SUCCESS;

//    HI_S32             s32ViCnt       = 1;
//    VI_DEV             ViDev          = 1;
//    VI_PIPE            ViPipe         = 0;
//    VI_CHN             ViChn          = 0;
//    HI_S32             s32WorkSnsId   = 0;
//    SAMPLE_VI_CONFIG_S stViConfig;

//    SIZE_S             stSize;
//    VB_CONFIG_S        stVbConf;
//    PIC_SIZE_E         enPicSize;
//    HI_U32             u32BlkSize;

//    VO_CHN             VoChn          = 0;
//    SAMPLE_VO_CONFIG_S stVoConfig;

//    WDR_MODE_E         enWDRMode      = WDR_MODE_NONE;
//    DYNAMIC_RANGE_E    enDynamicRange = DYNAMIC_RANGE_SDR8;
//    PIXEL_FORMAT_E     enPixFormat    = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
//    VIDEO_FORMAT_E     enVideoFormat  = VIDEO_FORMAT_LINEAR;
//    COMPRESS_MODE_E    enCompressMode = COMPRESS_MODE_NONE;
//    VI_VPSS_MODE_E     enMastPipeMode = VI_ONLINE_VPSS_ONLINE;

//    VPSS_GRP           VpssGrp        = 0;
//    VPSS_GRP_ATTR_S    stVpssGrpAttr;
//    VPSS_CHN           VpssChn        = VPSS_CHN0;
//    HI_BOOL            abChnEnable[VPSS_MAX_PHY_CHN_NUM];// = {0};
//    VPSS_CHN_ATTR_S    astVpssChnAttr[VPSS_MAX_PHY_CHN_NUM];

//    VENC_CHN           VencChn[1]  = {0};
//    PAYLOAD_TYPE_E     enType      = PT_H265;
//    SAMPLE_RC_E        enRcMode    = SAMPLE_RC_CBR;
//    HI_U32             u32Profile  = 0;
//    HI_BOOL            bRcnRefShareBuf = HI_FALSE;
//    VENC_GOP_ATTR_S    stGopAttr;

//    /*config vi*/
//    SAMPLE_COMM_VI_GetSensorInfo(&stViConfig);

//    stViConfig.s32WorkingViNum                                   = s32ViCnt;
//    stViConfig.as32WorkingViId[0]                                = 0;
//    stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.MipiDev         = ViDev;
//    stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.s32BusId        = ViDev;
//    stViConfig.astViInfo[s32WorkSnsId].stDevInfo.ViDev           = ViDev;
//    stViConfig.astViInfo[s32WorkSnsId].stDevInfo.enWDRMode       = enWDRMode;
//    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.enMastPipeMode = enMastPipeMode;
//    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[0]       = ViPipe;
//    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[1]       = -1;
//    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[2]       = -1;
//    stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[3]       = -1;
//    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.ViChn           = ViChn;
//    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enPixFormat     = enPixFormat;
//    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enDynamicRange  = enDynamicRange;
//    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enVideoFormat   = enVideoFormat;
//    stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enCompressMode  = enCompressMode;

//    /*get picture size*/
//    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.enSnsType, &enPicSize);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("get picture size by sensor failed!\n");
//        return s32Ret;
//    }

//    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enPicSize, &stSize);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("get picture size failed!\n");
//        return s32Ret;
//    }

//    /*config vb*/
//    memset_s(&stVbConf, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
//    stVbConf.u32MaxPoolCnt              = 2;

//    u32BlkSize = COMMON_GetPicBufferSize(stSize.u32Width, stSize.u32Height, SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
//    stVbConf.astCommPool[0].u64BlkSize  = u32BlkSize;
//    stVbConf.astCommPool[0].u32BlkCnt   = 10;

//    u32BlkSize = VI_GetRawBufferSize(stSize.u32Width, stSize.u32Height, PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
//    stVbConf.astCommPool[1].u64BlkSize  = u32BlkSize;
//    stVbConf.astCommPool[1].u32BlkCnt   = 4;

//    s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("system init failed with %d!\n", s32Ret);
//        return s32Ret;
//    }

//    /*start vi*/
//    s32Ret = SAMPLE_COMM_VI_StartVi(&stViConfig);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("start vi failed.s32Ret:0x%x !\n", s32Ret);
//        //goto EXIT;
//    }

//    /*config vpss*/
//    memset_s(&stVpssGrpAttr, sizeof(VPSS_GRP_ATTR_S), 0, sizeof(VPSS_GRP_ATTR_S));
//    stVpssGrpAttr.stFrameRate.s32SrcFrameRate    = -1;
//    stVpssGrpAttr.stFrameRate.s32DstFrameRate    = -1;
//    stVpssGrpAttr.enDynamicRange                 = DYNAMIC_RANGE_SDR8;
//    stVpssGrpAttr.enPixelFormat                  = enPixFormat;
//    stVpssGrpAttr.u32MaxW                        = stSize.u32Width;
//    stVpssGrpAttr.u32MaxH                        = stSize.u32Height;
//    stVpssGrpAttr.bNrEn                          = HI_TRUE;
//    stVpssGrpAttr.stNrAttr.enCompressMode        = COMPRESS_MODE_FRAME;
//    stVpssGrpAttr.stNrAttr.enNrMotionMode        = NR_MOTION_MODE_NORMAL;

//    astVpssChnAttr[VpssChn].u32Width                    = stSize.u32Width;
//    astVpssChnAttr[VpssChn].u32Height                   = stSize.u32Height;
//    astVpssChnAttr[VpssChn].enChnMode                   = VPSS_CHN_MODE_USER;
//    astVpssChnAttr[VpssChn].enCompressMode              = enCompressMode;
//    astVpssChnAttr[VpssChn].enDynamicRange              = enDynamicRange;
//    astVpssChnAttr[VpssChn].enVideoFormat               = enVideoFormat;
//    astVpssChnAttr[VpssChn].enPixelFormat               = enPixFormat;
//    astVpssChnAttr[VpssChn].stFrameRate.s32SrcFrameRate = 30;
//    astVpssChnAttr[VpssChn].stFrameRate.s32DstFrameRate = 30;
//    astVpssChnAttr[VpssChn].u32Depth                    = 0;
//    astVpssChnAttr[VpssChn].bMirror                     = HI_FALSE;
//    astVpssChnAttr[VpssChn].bFlip                       = HI_FALSE;
//    astVpssChnAttr[VpssChn].stAspectRatio.enMode        = ASPECT_RATIO_NONE;

//    /*start vpss*/
//    abChnEnable[0] = HI_TRUE;
//    s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, abChnEnable, &stVpssGrpAttr, astVpssChnAttr);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("start vpss group failed. s32Ret: 0x%x !\n", s32Ret);
//        goto EXIT1;
//    }

//    /*config venc */
//    stGopAttr.enGopMode  = VENC_GOPMODE_SMARTP;
//    stGopAttr.stSmartP.s32BgQpDelta  = 7;
//    stGopAttr.stSmartP.s32ViQpDelta  = 2;
//    stGopAttr.stSmartP.u32BgInterval = 1200;
//    s32Ret = SAMPLE_COMM_VENC_Start(VencChn[0], enType, enPicSize, enRcMode, u32Profile,bRcnRefShareBuf, &stGopAttr);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("start venc failed. s32Ret: 0x%x !\n", s32Ret);
//        goto EXIT2;
//    }

//    s32Ret = SAMPLE_COMM_VPSS_Bind_VENC(VpssGrp, VpssChn, VencChn[0]);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("Venc bind Vpss failed. s32Ret: 0x%x !n", s32Ret);
//        goto EXIT3;
//    }

//    /*config vo*/
//    SAMPLE_COMM_VO_GetDefConfig(&stVoConfig);
//    stVoConfig.enDstDynamicRange = enDynamicRange;
//    if (1 == u32VoIntfType)
//    {
//        stVoConfig.enVoIntfType = VO_INTF_BT1120;
//        stVoConfig.enIntfSync   = VO_OUTPUT_1080P25;
//    }
//    else
//    {
//        stVoConfig.enVoIntfType = VO_INTF_HDMI;
//    }
//    stVoConfig.enPicSize = enPicSize;

//    /*start vo*/
//    s32Ret = SAMPLE_COMM_VO_StartVO(&stVoConfig);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("start vo failed. s32Ret: 0x%x !\n", s32Ret);
//        goto EXIT4;
//    }

//    /*vpss bind vo*/
//    s32Ret = SAMPLE_COMM_VPSS_Bind_VO(VpssGrp, VpssChn, stVoConfig.VoDev, VoChn);
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("vo bind vpss failed. s32Ret: 0x%x !\n", s32Ret);
//        goto EXIT5;
//    }

//    s32Ret = SAMPLE_COMM_VENC_StartGetStream(VencChn, sizeof(VencChn)/sizeof(VENC_CHN));
//    if (HI_SUCCESS != s32Ret)
//    {
//        SAMPLE_PRT("Get venc stream failed!\n");
//        goto EXIT6;
//    }

//    PAUSE();

//    SAMPLE_COMM_VENC_StopGetStream();

//EXIT6:
//    SAMPLE_COMM_VPSS_UnBind_VO(VpssGrp, VpssChn, stVoConfig.VoDev, VoChn);
//EXIT5:
//    SAMPLE_COMM_VO_StopVO(&stVoConfig);
//EXIT4:
//    SAMPLE_COMM_VPSS_UnBind_VENC(VpssGrp, VpssChn, VencChn[0]);
//EXIT3:
//    SAMPLE_COMM_VENC_Stop(VencChn[0]);
//EXIT2:
//    SAMPLE_COMM_VPSS_Stop(VpssGrp, abChnEnable);
//EXIT1:
//    SAMPLE_COMM_VI_StopVi(&stViConfig);
//EXIT:
//    SAMPLE_COMM_SYS_Exit();
//    return s32Ret;
//}


MainWindow::MainWindow(QWidget *parent) :
    QMainWindow(parent),
    ui(new Ui::MainWindow)
{
    ui->setupUi(this);


    QWSServer::setBackground(QColor(0,0,0,0));
    SAMPLE_VIO_ViOnlineVpssOnlineRoute(0);


}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_GPIOPutton_released()
{
   gpio *gpio1 = new gpio;
   gpio1->show();
}

void MainWindow::on_SocketPutton_released()
{
    socket *socket1 = new socket;
    socket1->show();
}

void MainWindow::on_FilePutton_released()
{
    file *file1 = new file;
    file1->show();
}

void MainWindow::on_SerialPutton_released()
{
    serial *serial1 = new serial;
    serial1->show();
}

void MainWindow::on_ThreadPutton_released()
{
    Thread *thread1 = new Thread;
    thread1->show();
}

void MainWindow::on_ImagePutton_released()
{
    Image *image1 = new Image;
    image1->show();
}
