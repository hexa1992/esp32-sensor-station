# Third-party notices

The ESP32 Sensor Station firmware is built with the following third-party components. Their licenses apply only to the respective third-party material and do not replace the licenses assigned to this project's own files in [`LICENSING.md`](LICENSING.md).

## Arduino core for the ESP32

- Component: Arduino core for the ESP32 2.0.17
- PlatformIO package: `framework-arduinoespressif32@3.20017.241212+sha.dcc1105b`
- Upstream source: https://github.com/espressif/arduino-esp32/tree/2.0.17
- Declared license: LGPL-2.1-or-later
- License text: [`LICENSES/LGPL-2.1-or-later.txt`](LICENSES/LGPL-2.1-or-later.txt)

The core is linked into the distributed firmware image. The project source, pinned package versions, build configuration and release metadata provide the information needed to rebuild the firmware with a modified compatible framework. The device does not require a vendor signature for installing a locally rebuilt image.

## Espressif IoT Development Framework

- Component: ESP-IDF 4.4.7 and the components bundled with the selected Arduino-ESP32 package
- Upstream source: https://github.com/espressif/esp-idf/tree/v4.4.7
- Main project license: Apache-2.0
- License text: [`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)

Individual ESP-IDF components and bundled third-party libraries can carry their own compatible notices and licenses. Their upstream notices remain authoritative and are not replaced by this summary.

## PlatformIO Espressif 32 platform

- Component: PlatformIO Espressif 32 platform 6.13.0
- Upstream source: https://github.com/platformio/platform-espressif32
- Declared license: Apache-2.0
- License text: [`LICENSES/Apache-2.0.txt`](LICENSES/Apache-2.0.txt)

This platform package is a build dependency and is not itself copied into the firmware as an application component.

## Additional project dependencies

The current `platformio.ini` declares no additional `lib_deps`. When a dependency is added later, this notice and the release license bundle must be updated before publication.
