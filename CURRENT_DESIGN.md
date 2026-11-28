# QueueCaller 当前版本入口

2026-11-27用户要求仅保留V1、V2、V3三个大版本。优先于旧审查资料中的“当前/唯一/保留所有历史”表述。

## V1 飞线第一版

[目录说明](cad/V1_flywire/README.md) · `cad/V1_flywire/QueueCaller_V1.FCStd`。
旧凸起壳＋左右H08按钮。保留用户确认范围、BOM和几何收据；旧试盘/中间按钮CAD不再保留。

## V2 飞线第二版

2026-11-27最新：用户确认USB其余对齐关系，保持孔位和外凹位。通口改11.8×4.8，根部避空12.4×5.6、深0.8，参考金属外壳/焊锡仍未实测；同一小样入口（本地开发档案，本源码包未附 / local development archive, not bundled）已更新，先验贴平。旧局部落座FAIL保留，本轮新避空实配NOT_RUN，不推进整壳打印。

[目录说明](cad/V2_flywire/README.md) · `cad/V2_flywire/QueueCaller_V2.FCStd`。
沿用114×72平直壳和带线装配，取消原USB缺口/底盖长舌片，两压片6.35×8×2.4。ESP32原生USB朝壳内，180°与2.5垫高保留，没有新增板位平移。

唯一3MF为`cad/V2_flywire/QueueCaller_V2_VIEW_PROVISIONAL.3mf`，单板左合盖、右开盖、底盖在后侧；全部对象不可打印。独立网格/坐标和P1S静态兼容通过，目标Studio GUI/实切NOT_RUN。母座安装位已按用户实测20.07×6.82及确认孔边距更新：孔径2.44/孔距16.13为对称派生值，凹位20.57×7.32、单边0.25试配间隙，尾板通过口收为阶梯形。增加两颗Ø2×5参考螺钉说明装法；104共享网格/208实例。对齐已获用户确认，新根部避空实配、片厚和焊后包络仍待验，整机PROVISIONAL；不能直接当最终打印排盘。当前几何证据在`cad/V2_flywire/evidence/usb_mount_update/`，原18.8失败记录为历史。

V2 USB当前局部打印试样在usb_fit/README.md（本地开发档案，本源码包未附 / local development archive, not bundled），独立一份3MF仅含一个打印件；与上述查看工程用途不同。先试孔位和间隙，结果写回fit_log后再考虑整壳；小样不提供整机资格。

## V3 原飞线接法转板

2026-11-28按用户最新要求恢复原实际飞线供电/驱动：10件、只有RGB三只330Ω。显示3V3、DAT4/CLK3直接连接，按钮Undo1/Next0内部上拉，原RGB5/6/7，原HNB09A03正GPIO10/负GND直连。无新增电平转换、驱动或电源外围，不自行替换元器件型号。

[当前电路与检查](cad/V3_pcb/FLYWIRE_TRANSFER_REVIEW.md) · [KiCad](cad/V3_pcb/kicad/QueueCaller_Control.kicad_pro) · [唯一CAD](cad/V3_pcb/CAD/QueueCaller_V3.FCStd) · [10件BOM](cad/V3_pcb/BOM.csv) · [新V3固件](firmware/ble-status-poc/V3_TEST.md)。原飞线源码保留，先前22件包及另一脚表的旧V3二进制作废，须重取当前包。

板框/六孔/排母及保留器件位置保持，CAD由新PCB STEP更新并移除12件；未加外壳结构。ERC/DRC/未连/一致性/独立网表与制造读回通过，详细结果见当前manifest。PCB到货后的功能、电流/温升和自然带线合盖仍NOT_RUN；公头继续按已有8.18×2.43截面与图片估算的12×10×5包络做名义空间核对。

## 共同约定

各版安装图是必须交付的一部分：三版安装图浏览器（本地开发档案，本源码包未附 / local development archive, not bundled）。每版`assembly/steps`为带说明安装图，`assembly/video`为同号16:9无字底图，另附安装说明、镜头CSV和源CAD SHA。模型变更后同步更新，不把安装图示意偏移当作完整路径或实物验证。

原生FCStd/KiCad为当前几何/电路真源；小版本构建链和重复输出已删除，后续从当前源修改、使用tools导出，不恢复旧路径。historical证据保留原源SHA和原路径用于追溯，不表示文件仍存在。切片、实物、电气、量产状态独立，不据文件整理提升。

清理证据见`docs/maintenance/2026-11-27-major-versions/`。独立固件和接线材料未删除，源代码权属仍按AGENTS.md和软件入口。
