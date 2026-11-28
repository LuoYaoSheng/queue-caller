# QueueCaller BLE 状态固件

2026-11-28新增：[V3 PCB到板测试说明](V3_TEST.md) · 当前V3烧录包（本地开发档案，本源码包未附 / local development archive, not bundled） · 编译与模拟记录（本地开发档案，本源码包未附 / local development archive, not bundled）。当前V3已恢复原台架实际脚表RGB5/6/7、Undo1/Next0、DAT4/CLK3、蜂鸣10直连；显示3V3及按钮/总线内部上拉。旧V3脚表包作废，仍用独立V3固定引脚入口，避免默认飞线程序的扫脚。默认构建仍为原飞线版；原飞线app_main、BLE代码及冻结头文件保持原字节。

构建并打包V3（只编译，不扫描串口、不烧录）：

```sh
bash tools/build_v3_firmware.sh
python3 tools/check_v3_firmware.py
```

V3独立构建目录默认`/tmp/queuecaller-v3-pcb-build`，配置为`sdkconfig.defaults;sdkconfig.v3`，使用ESP32-C3默认2MiB工厂分区、app@0x10000。发布包在`releases/v3/`。原模拟器的4MiB实验分区与V3不同，不能混用。脚表已对当前KiCad网表核对，V3/飞线/模拟器三种目标均编译通过；实际PCB仍NOT_RUN。V3保留既有BLE线上协议，具体限制见测试说明。

独立 ESP-IDF 5.4.4 开发目标。完全飞线样机使用 2026-11-23 台架程序的本地控制循环，继续使用该记录中的按键、蜂鸣器和 RGB 头文件。BLE 任务只取当前号码和显示器就绪快照。旧台架程序、冻结分享包和 R3 控制板各有独立入口。

在 QueueCaller 根目录构建完全飞线目标。生成的 sdkconfig 放在构建目录中。

```sh
source ~/esp/export.sh
build_dir=$(mktemp -d /tmp/queuecaller-flywire.XXXXXX)
IDF_COMPONENT_MANAGER=0 idf.py -C firmware/ble-status-poc -B "$build_dir" -D SDKCONFIG="$build_dir/sdkconfig" build
```

裸 ESP32-C3 SuperMini 台架另用一个空构建目录，加上 `-D 'SDKCONFIG_DEFAULTS=sdkconfig.defaults;sdkconfig.supermini'`。该目标使用 4 MiB 台架分区表，蓝牙名称为 QC037-Sim；每两秒递增模拟号码，Device Info 显式置模拟位，显示器就绪位恒为零。它不访问应用 GPIO。烧录需要确认目标板、容量、旧分区与备份。

协议服务为 `589a67e2-d24d-46f4-80e8-f9b3888806d7`。同前缀尾字节 d8 为 Device Info，d9 为 Status，两项均只读。Device Info 为 14 字节，依次是 ASCII QC、版本 1、型号代码 1、变体代码 1（最高位表示台架模拟）、固件版本三字节、芯片蓝牙标识六字节。Status 为 6 字节，依次是 ASCII QS、版本 1、显示器就绪位、当前号码（无符号小端 16 位，0 至 9999）。标识系设备自报，协议不提供 L2/L3 认证。断开后重新广播。
