# QueueCaller

An ESP32-C3 DIY queue caller with a TM1650 four-digit display, two buttons, an RGB LED and a 3D-printed enclosure.

[GitHub](https://github.com/LuoYaoSheng/queue-caller) · [Gitee公开版](https://gitee.com/luoyaosheng/queue-caller-open) · [官网项目页](https://i2kai.com/showcase/queue-caller/) · [B站制作视频](https://www.bilibili.com/video/BV1mb1NzoE7d/)

QueueCaller离线基础版开源，商用系统独立私有。本仓包含原创代码、硬件设计和可编辑3D/CAD源；GitHub和Gitee同步同一份经过筛选的公开源码。The offline/basic project is open source. Commercial systems and customer assets are separate and are not included.

| Version | Native sources / 3D design | Current status |
| --- | --- | --- |
| [V1](cad/V1_flywire/README.md) | Original raised hand-wired enclosure · 本次DIY影片版本 | Historical first build; green LED off, buzzer weak |
| [V2 — 新版飞线3D](cad/V2_flywire/README.md) | Revised flat hand-wired enclosure | PROVISIONAL; current USB fit still needs physical checks |
| [V3 — 新版PCB集成3D](cad/V3_pcb/README.md) | Current PCB integration / FreeCAD + KiCad sources | PROVISIONAL; physical function/current/temperature/closure NOT_RUN |

V3 is the newest PCB design line; V2 remains the newer hand-wired enclosure line. 每个大版本只有一个当前原生CAD，见各目录及[SOURCE_MANIFEST](SOURCE_MANIFEST.json)。安装图由对应CAD生成；爆炸位置不证明真实装入路径。No software or CAD result here is a claim of complete electrical, mechanical or manufacturing validation.

## Native 3D previews / 新版3D预览

| V1 · 本片旧凸起飞线版 | V2 · 新版平直飞线3D | V3 · 新版PCB集成3D |
| --- | --- | --- |
| ![V1](cad/V1_flywire/assembly/steps/13.png) | ![V2 newer hand-wired enclosure](cad/V2_flywire/assembly/steps/16.png) | ![V3 latest PCB-integrated design](cad/V3_pcb/assembly/steps/17.png) |

These images derive from the matching native CAD sources. All test/fit limitations remain version-specific.

## Firmware

[Local prototype firmware](firmware/ble-status-poc/README.md) · [V3 board test notes](firmware/ble-status-poc/V3_TEST.md) · [Frozen V1 source notes](share/flywire/firmware/README.md)

The basic prototype shows a number, advances with the right button, undoes with the left button, and resets after holding both buttons for about three seconds. Numbers are held in RAM. Firmware variants and historical wiring must be read separately. Do not flash a different hardware version's image.

## V1 first build

[Actual wiring and results](docs/V1_FIRST_BUILD.md). This is one prototype across several sessions. The final green LED stayed off and the buzzer was weak. It is assembled, but has not passed a full electrical acceptance test. The documentary and raw footage are not bundled in the source repository. Watch the complete V1 build on [Bilibili](https://www.bilibili.com/video/BV1mb1NzoE7d/) or visit the [website video page](https://i2kai.com/videos/queuecaller-v1-first-build/).

## Licensing

- Original code: [MIT](LICENSES/MIT.txt).
- Original hardware and 3D/CAD design: [CERN-OHL-P v2](LICENSES/CERN-OHL-P-2.0.txt).
- Original written documentation: [CC BY 4.0](LICENSES/CC-BY-4.0.txt).

See [LICENSE](LICENSE) and [third-party notices](THIRD_PARTY_NOTICES.md). These are licenses for separate categories, not a blanket relicense of dependencies, supplier materials, media or commercial systems. No warranty; inspect and test the actual hardware before use.

## Contributing

[Contributing](CONTRIBUTING.md). Report the hardware version, source SHA, reproduction steps and actual checks. Distinguish measured, datasheet and assumed dimensions; report unperformed tests as NOT_RUN. Contributions should preserve native CAD, BOM, assembly and firmware consistency.
