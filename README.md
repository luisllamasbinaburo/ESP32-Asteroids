# ESP32-Asteroids

Pilot a vector ship through four fields of tumbling, fragmenting rocks.

<p align="center"><img src="docs/images/demo.gif" width="432" alt="ASTEROIDS running on the M5StickC Plus simulator"></p>

![ESP32](https://img.shields.io/badge/platform-ESP32-blue)
![M5StickC Plus](https://img.shields.io/badge/device-M5StickC%20Plus-orange)
![Arduino](https://img.shields.io/badge/framework-Arduino-00979D)
![License](https://img.shields.io/badge/license-Apache--2.0-blue)

## How to play

Large rocks split into two fragments and earn 20 points. Each fragment earns 50. The ship starts with three lives. A temporary shield covers each new wave and respawn.

Hold A or B to rotate left or right. Tilt to accelerate in the display plane. The ship sends out a pulse automatically every 240 ms.

| State | Device | Windows simulator |
|---|---|---|
| Demo | Press A or B to start | Z or X |
| Playing | A and B plus tilt | Z and X plus arrow keys |
| Pause or resume | Press both buttons together | Space |
| Game over | A to retry, B for demo | Z to retry, X for demo |

The game boots into an automatic demonstration. Starting a game resets the score. Keep the screen level at the start to avoid accidental movement.

![Gameplay](docs/images/action.png)

## How it works

The ship, rocks and pulses wrap around the playfield. A fixed pool holds the fragments, while a rotating ten-vertex outline gives each rock a distinct silhouette. The demo estimates where the nearest rock will be when a pulse reaches it.

The ESP32 draws a 240 × 135 RGB565 canvas. A fixed 20 ms simulation step keeps gameplay independent of the display refresh rate. Two eight-row DMA buffers transfer the frame to the screen. The serial monitor reports memory use and frame timing at 115200 baud.

## Hardware

| Board | Landscape output |
|---|---|
| M5StickC Plus | Native 240 × 135 |
| M5Stack Core2 | 320 × 180 centred on 320 × 240 |

1. Select the board from the M5Stack package in Arduino IDE.
2. Install [M5Unified](https://github.com/m5stack/M5Unified) and [M5GFX](https://github.com/m5stack/M5GFX), both version 0.3.1.
3. Open [Asteroids.ino](Asteroids/Asteroids.ino), select the serial port and upload.

For an isolated build with Git and Arduino CLI, install m5stack:esp32 2.0.8 first. Then run these commands from a fresh checkout.

~~~sh
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5GFX.git build/M5GFX
git clone --depth 1 -b 0.3.1 https://github.com/m5stack/M5Unified.git build/M5Unified
arduino-cli compile --fqbn m5stack:esp32:stickc_plus --library build/M5GFX --library build/M5Unified Asteroids
arduino-cli compile --fqbn m5stack:esp32:core2 --library build/M5GFX --library build/M5Unified Asteroids
~~~

[Config.h](Asteroids/Config.h) contains display settings and TiltGain. Device controls and display timing still need testing on physical hardware.

## Play on Windows

Build with CMake and a C++17 compiler. The Windows target is a native keyboard player. The automatic renderer and tests are portable.

~~~powershell
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
~~~

Launch **arcade_play.exe** from build/tools/simulator or its Release folder. Press Escape to close the window. To regenerate the screenshots and GIF, install ImageMagick 7 and run ./tools/simulator/make_images.ps1. See the [simulator notes](tools/simulator/README.md).

## Project structure

~~~text
Asteroids/
├── Asteroids.ino    Device controls and display
├── Config.h          Settings
└── Game.h / .cpp     Rules, demo player and rendering
tools/simulator/      Windows player and portable demo exporter
tests/                CTest checks
docs/images/          Generated GIF and PNGs
~~~

## License

[Apache License 2.0](LICENSE). Original arcade artwork drawn in C++. The display and simulator code builds on [ESP32-Kaleidoscope](https://github.com/luisllamasbinaburo/ESP32-Kaleidoscope). The bitmap alphabet comes from [ESP32-EnterpriseD](https://github.com/luisllamasbinaburo/ESP32-EnterpriseD) by [Luis Llamas](https://www.luisllamas.es).
