# V3 原飞线接法转板 · 仅RGB三只电阻

2026-11-28。用户要求恢复原来已使用的供电与驱动，不自行加外围。本文件为当前复核入口；此前22件/5V显示/电平转换/蜂鸣三极管版本失效。

## 当前电路

| 功能 | 接法 |
|---|---|
| 主控 | 原SuperMini、原两排母可拔插；外部5V经裸USB公头插自身USB，无另一电源入口 |
| 显示 | J4.1=主控3V3，2=GND，3=CLK GPIO3，4=DAT GPIO4；直接连接，启用MCU内部上拉 |
| 按钮 | SW1左撤回GPIO1、SW2右下一位GPIO0；按下接地，只用内部上拉及软件去抖 |
| RGB | 原用户共阴5mm灯，GPIO5/6/7各串330Ω；焊盘1红、2共阴地、3绿、4蓝 |
| 蜂鸣器 | 原HNB09A03，长正脚GPIO10，短负脚GND；恢复原直连接法 |

10个装配件：两排母、两只板载B3F按钮、原RGB、原HNB蜂鸣器、GH4、三只0805/330Ω。移除12件：R7/R10/R13/R14/R17/R18、Q1/Q2/Q3、D2、C3/C9。无新增电平转换、外部上拉、驱动、稳压或离散电容。SuperMini和显示模块已有各自板载器件，原样保留。

板框88×65.5、1.6厚、六孔、排母和所有保留器件的焊盘位置/孔径不变；22个GND过孔保留。器件焊盘69→42，少27个。7个测试焊盘及6个安装孔是PCB特征，不是待焊元件。5V仅留主控针及测试点，不给显示/蜂鸣器供电。

## 原接法依据

- 用户本轮明确指令与 `share/flywire/wiring/元器件脚序确认.md` 的蜂鸣器直连记录。
- `share/flywire/firmware/README.md` 记录显示3.3V使用；`docs/validation/flywire-bench-20261123/README.md` 的台架实际DAT4/CLK3曾点亮并加减。冻结图的SDA3/SCL4与实际台架相反，本次按实际成功脚表，不照搬冻结常量。
- RGB用户尺寸图编号4B/3G/2K/1R，与用户“蓝绿地红”的观察记录一致；取消此前Kingbright 1R/2K/3B/4G替代件定义。蜂鸣器回到HNB09A03，不再用GMD0955YB替代。
- 冻结资料中“建议外部驱动”与“临时直连”文字并存。本次执行用户指定实际直连接法，原飞线文件不改。原先能显示/发声不等于GPIO负载电流、温升与全部状态已实测，本次仍明确NOT_RUN，不据此擅自加驱动或换器件。

## 实际数字检查

| 检查 | 结果 |
|---|---|
| KiCad10.0.7 ERC / DRC / 未连 / 原理图一致性 | 全部0，无新增豁免 |
| 独立XML对全部剩余PCB引脚 | 通过；显示3V3直连、蜂鸣GPIO10直连、RGB和按钮的逐脚网络匹配 |
| 元件/位置/原GND过孔 | 10件、3只330Ω，原位置/孔径与22个GND过孔保持 |
| 保守DFM临时规则叠加 | 最终0；孔环0.18、孔铜0.28、孔孔0.45、字高1.0、字线宽/丝印间距0.15；不放宽正式规则 |
| Gerber完整、对齐 | 必需7层＋PTH/NPTH齐全、对齐，0报告项 |
| X2 / Excellon独立读回 | F30/B47铜焊盘记录网络/坐标匹配；57个PTH（含29过孔）＋6个NPTH孔径和孔位匹配 |
| 原理图 / 完整PCB / 跨域 | 已运行；跨域0项，原始扫描保留 |
| EMC | 已运行，2 error/11 warning/6 info。启发式error为GPIO4/LED_R局部参考面覆盖；GND是1个岛、无断开焊盘。约25kHz显示及状态LED的短段/禁铺区域回流缺口按开发样板记录，不新增元件追求分数，不声称EMC认证 |
| 热 / SPICE / 生命周期 | 热脚本运行但缺量化损耗数据SKIPPED；无SPICE仿真器，未运行。已有件复用，库存/寿命未新验证，不声称批量采购放行 |
| 固件 / CAD / 组装图 | 各自验证及源SHA见当前manifest/validation；必须与新10件及新脚表一致，不沿用旧包 |

扫描KO-001把安装孔自己的螺钉禁区、显示夹具区允许的过孔按包围盒泛化；已按原文件 `pads allowed` / `vias allowed` 核对，原生DRC通过。普通手焊样板保留少量焊盘近过孔的吸锡注意项，不默认加特殊填孔工艺。用户RGB/HNB仅有原规格图/实物记录，不伪造供应商SKU已认证。

## 当前交付与状态

- 检查：`python3 tools/check_simple_carrier.py` 自动选择本版；原生源仍在 `kicad/QueueCaller_Control.*`。
- BOM：`BOM.csv` 10件；图：`views/PCB_ASSEMBLY.png` 和 `views/power_paths/V3_POWER_FRONT.png`、`V3_POWER_BACK.png`。
- 唯一CAD从当前PCB STEP同步，移除12件及真实钻孔；其余壳/电池/模块位置不动，不加结构、不生成3MF。17步安装图绑定新CAD SHA。
- 裸板包仍为 `fabrication/QueueCaller_V3_BARE_PCB_PROTOTYPE.zip`。以前下载的22件包失效，须重新下载；manifest给出本次PCB和ZIP指纹。
- V3固件仍在 `firmware/ble-status-poc/releases/v3/`，按实际台架脚表固定引脚、不扫脚；原飞线版保留。先前RGB0/1/3、按钮4/5的旧V3二进制失效。

数字检查通过可少量裸板开发打样。当前补丝印包已上传嘉立创（当前账号文件ID 102529032）；订单/报价状态以 `evidence/jlc_order/order_status.json` 为准，未烧录；实物功能、GPIO电流/温升及自然合盖仍NOT_RUN。详细数据在 `evidence/flywire_transfer/`；制造读回与DFM数据在 `evidence/preorder/` 当前文件。

## 本次下单准备增量

仅补46处实际丝印及同型号电阻采购编号/资料路径；铜层、阻焊、板框和钻孔的导出内容排除生成时间后与原三电阻包完全一致，见 `evidence/jlc_order/copper_drill_unchanged.json`。ERC/DRC/逐脚网表及保守DFM重新通过，CAD几何与固件引脚不受影响；早前全电气/EMC扫描仍是原同电路的历史检查，不冒充此次重跑。丝印PNG由当前KiCad导出，不将CAD无丝印材质图当作板上实际标识。只贴R1/R2/R3的BOM与底面坐标在fabrication/assembly，5板共15只。工厂贴片匹配/稿件与实物仍待完成。
