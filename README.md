# Hi3516CV500 嵌入式摄像头

## 1. 项目简介

这个 Qt 应用运行在海思 Hi3516CV500 开发板上。启动后，板端从 GC2053 摄像头采集一路 1080p、30 fps 图像，通过 HDMI 显示预览。打开主界面的 **Image** 页面，可以在预览时调节曝光、锐化相关参数和手动白平衡。

同一路画面也送入 H.265 硬件编码器。当前版本启用了编码通道，取出码流的调用保留为注释，因此运行应用时不会自动生成录像文件。主界面的 **Socket** 页面用于独立的 UDP 文本收发测试。

## 2. 工程结构

```text
hi3516camera/
├── MyProject.pro                       # qmake 构建入口、传感器配置、MPP 库依赖
├── main.cpp                            # 创建 Qt 应用并显示主窗口
├── mainwindow.cpp / .h / .ui           # 初始化视频链路，提供六个功能入口
├── image.cpp / .h / .ui                # ISP 锐化、曝光和白平衡调节
├── gpio.cpp / .h / .ui                 # GPIO7_4 初始化和高低电平控制槽
├── socket.cpp / .h / .ui               # UDP 文本收发
├── serial.cpp / .h / .ui               # UART 参数设置、发送与接收
├── file.cpp / .h / .ui                 # INI 配置文件读写
├── thread.cpp / .h / .ui               # 工作线程、存储设备热插拔事件
├── form.cpp / .h / .ui                 # 预留窗体，尚未接入主界面
├── .gitignore
└── README.md
```

应用依赖的海思 SDK 由使用者另行准备，所需目录见第 5 节。

## 3. 功能模块与控制原理

```mermaid
flowchart LR
    Camera["GC2053"] -->|MIPI| VI["VI / ISP · 采集与图像处理"]
    VI -->|在线模式| VPSS["VPSS · 视频预处理"]
    VPSS --> VO["VO · HDMI 预览"]
    VPSS --> VENC["VENC · H.265 编码"]
    Panel["Image 调参面板"] -->|读写 Pipe 0 属性| VI
```
```mermaid
flowchart LR
    Camera["GC2053"] -->|MIPI| VI["VI / ISP · 采集与图像处理"]
    VI -->|在线模式| VPSS["VPSS · 视频预处理"]
    VPSS --> VO["VO · HDMI 预览"]
    VPSS --> VENC["VENC · H.265 编码"]
    
```
主窗口启动时分配视频缓冲池，配置传感器和 VI 管线，再将 VPSS 通道同时绑定到显示和编码模块。编码分支采用固定码率（CBR）和 SmartP 图像组模式。GUI 的参数调节直接作用于正在使用的 ISP 管线。

| 界面入口 | 功能与控制原理 |
| --- | --- |
| **Image** | 滑块先读取 Pipe 0 的 ISP 属性，再修改并写回。锐化滑块调整肤色区域的 U/V 上限，曝光滑块更新曝光参数，红、蓝增益滑块切换到手动白平衡并分别调整对应通道。 |
| **GPIO** | 打开页面时，程序调用板端 `himm` 工具配置 GPIO7_4 并输出低电平。源码提供置高、置低两个槽函数，当前窗体尚未放置对应按钮。 |
| **Socket** | 监听本机 UDP 50053 端口，并在界面显示收到的文本。点击发送时，文本发往环境变量 `HI3516_UDP_PEER` 指定的主机，目标端口为 5555。 |
| **Serial** | 选择 UART 和波特率后，以 8N1 格式打开串口。界面负责发送文本，接收线程把收到的内容打印到程序终端。 |
| **File** | 使用 `QSettings` 向 `/opt/Test.ini` 写入五个整数配置项，也可读回并在终端输出。 |
| **Thread** | 存储线程监听 Linux Netlink 热插拔事件，按分区名尝试挂载到 `/opt/SD` 或卸载。当前实现可能重复处理同一事件。另一个线程用于按钮移动演示，其信号和槽的签名尚未匹配。 |

## 4. 硬件配置

| 模块 | 型号 / 接口说明 |
| --- | --- |
| 主控 | 海思 Hi3516CV500，使用芯片的 VI、ISP、VPSS、VO 和 VENC 模块。 |
| 图像传感器 | GalaxyCore GC2053，MIPI 接口。工程使用单路 1920 × 1080、30 fps、10 bit 输入配置。 |
| 显示输出 | HDMI 显示器，用于查看摄像头预览和板端 Qt 界面。 |
| GPIO | GPIO7_4。寄存器配置与当前板型有关，外接电路应以所用板卡原理图为准。 |
| 串口 | 可选 `/dev/ttyAMA1` 或 `/dev/ttyAMA4`，支持 9600、115200 波特率。 |
| 网络与存储 | UDP 文本测试需要可互通的网络。存储演示匹配 `/dev/sda1`、`/dev/sdb1` 或 `/dev/sdc1`。 |

## 5. 软件环境

| 项目 | 配置 |
| --- | --- |
| 目标平台 | 32 位 ARM Linux，原 SDK 配置对应 Linux 4.9.y。 |
| GUI 框架 | 原工程使用 Qt for Embedded Linux 4.8.7 的 Core、Gui、Network 模块。主窗口使用 Qt 4 的 QWS 窗口系统。 |
| 构建工具 | qmake、GNU make、`arm-himix200-linux-gcc` 和 `arm-himix200-linux-g++`。qmake 需使用开发板对应的交叉编译配置。 |
| 媒体依赖 | 与板端驱动和 ABI 匹配的 Hi3516CV500 MPP SDK，包含示例公共源文件、MPI/ISP 接口与库、GC2053 等传感器库。 |
| 板端工具 | GPIO 演示使用 `himm`。文件和存储演示分别需要对 `/opt/Test.ini` 的写权限，以及对 `/opt/SD` 的挂载权限。 |

### 准备 SDK

将有权使用的配套开发包按以下结构放在仓库的 `sdk/` 目录，或用 `HISI_SDK_ROOT` 指向具有相同结构的外部目录。完整的源文件和链接库清单见 [MyProject.pro](MyProject.pro)。

```text
sdk/
├── common/     # sample_comm.h、loadbmp 和 sample_comm_* 公共示例源码
├── include/    # hi_common.h、mpi_isp.h 等 MPP 头文件
└── lib/        # libmpi、libisp、传感器及工程引用的其他链接库
```

### 构建与运行

在 Linux 开发机上加载板卡工具链环境，确认 `qmake -v` 对应目标 Qt。使用外部 SDK 时，从仓库根目录执行以下命令，将示例路径替换为本机实际路径。

```sh
mkdir -p build
cd build
qmake ../MyProject.pro "HISI_SDK_ROOT=/path/to/hi3516cv500-sdk"
make -j2
```

如果 SDK 已放在仓库的 `sdk/` 下，qmake 命令可简写为 `qmake ../MyProject.pro`。生成的可执行文件为 `build/MyProject`。

将 `MyProject` 部署到已加载 MPP 驱动、传感器驱动和配套运行库的开发板，接上 GC2053 和 HDMI 显示器。将应用作为 Qt 4 窗口服务器启动时，在开发板上运行以下命令。仅在使用 UDP 发送功能时需要设置接收方 IP。

```sh
# 将示例 IP 替换为 UDP 接收端的实际地址
export HI3516_UDP_PEER=192.0.2.10
./MyProject -qws
```

本次在 x86_64 Linux 上用 Qt 5.15.13 检查了 qmake 工程和 8 个界面文件，并编译了不依赖 QWS 的 8 个应用源文件。完整 ARM 链接、HDMI 输出和实机采集仍需在配套环境验证。

本仓库公开 Qt 应用源码，暂未指定开源许可证。海思 SDK 的示例、头文件和库由各自的许可条款约束。
