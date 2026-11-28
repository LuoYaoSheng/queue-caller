# V1 first build / 首次飞线制作

[完整制作视频 · Bilibili](https://www.bilibili.com/video/BV1mb1NzoE7d/) · [官网视频与项目资料](https://i2kai.com/videos/queuecaller-v1-first-build/)

V1 uses the original raised enclosure. Several recording sessions follow the same prototype: the earliest wooden-table clips show an unsoldered jumper-wire build, followed by wiring, soldering, test fitting and assembly. Later versions have separate directories.

2026-11-28 owner-confirmed final connections (not a new measurement):

| GPIO | As-built role |
| --- | --- |
| 1 | Left / undo |
| 0 | Right / next |
| 5 | RGB red through 330 ohm |
| 6 | RGB green through 330 ohm |
| 7 | RGB blue through 330 ohm |
| 10 | Directly to HNB09A03 buzzer positive; negative to GND |
| 4 | TM1650 communication A |
| 3 | TM1650 communication B |

No separate low-side buzzer driver was installed. This records the prototype, not a recommended general drive circuit. GPIO current, supply margin, temperature and reliability have not been verified. DATA/CLOCK correspondence of the two display wires remains unverified for this filmed unit; historical bench and frozen firmware definitions differ.

Six GND wires = one ESP32-C3 ground input plus five peripheral returns: TM1650, left button, right button, RGB common cathode and buzzer negative. The confirmed power branch is ESP32-C3 3V3 → distribution board 3V3 rail → TM1650 VCC. Do not assume every peripheral is supplied by that rail.

The final continuous demonstration includes right-button increment, left-button undo, another increment, holding both buttons for roughly three seconds to reset, and release at0000. The green LED did not light and the buzzer was weak. Mechanical assembly does not mean every electrical check passed.

V1 frozen source is retained as history; no changes to frozen files were made for this source release. The D5 documentary has formal Chinese/English1080p exports. The Chinese main film is public on Bilibili; the links above point to the finished video.
