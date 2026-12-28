# Device flash bundle

These four binaries are the exact files from the last successful PlatformIO upload to the LilyGO T-QT Pro, captured from the local build on 2026-12-27. The firmware source is in commit `730c9b3` (the subsequent changes before that upload were documentation only).

Target: ESP32-S3 T-QT Pro, 4 MB flash. PlatformIO platform: `espressif32@6.12.0`. The board and TFT_eSPI sources used for this build came from `Xinyuan-LilyGO/T-QT` revision `230f0c0ea7677fdde29ca7a49a419dbf597e6b3e`.

| File | Flash address | Bytes | SHA-256 |
| --- | ---: | ---: | --- |
| `bootloader.bin` | `0x0000` | 15,104 | `e01a2300de23c8d601e9f2a37684b5dbc83ae37132d5a8833e23520afd895f92` |
| `partitions.bin` | `0x8000` | 3,072 | `148b959cbff1c38aa8e1d5c0ba9d612c54997b945e56a63f41223eef650653a1` |
| `boot_app0.bin` | `0xe000` | 8,192 | `f94c5d786a7a8fab06ac5d10e33bf37711a6697636dc037559ea19cc410a17f0` |
| `firmware.bin` | `0x10000` | 355,696 | `afe6c61b2e13087c3dd4532b0a230ebd94ef0b603666d74bfa6dcc678475fb6d` |

This preserves the flashed image and its flash layout; it is not a release or a STREAM conformance claim. The current `platformio.ini` still refers to temporary vendor paths on the original development machine, so a fresh clone is not yet self-contained for rebuilding.
