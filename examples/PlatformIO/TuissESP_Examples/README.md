# TuissESP PlatformIO Examples

Open this folder as a PlatformIO project.

- Edit `kBlindModel` and `kBlindIdMac` in `src/main.cpp`
- Select one of the example environments in `platformio.ini`
- `platformio.ini` resolves the local `TuissESP` library from the repo root via `lib_extra_dirs`
- The default board in `platformio.ini` is `esp32-s3-devkitc-1`
- Change the `board` setting if your hardware uses a different ESP32 target
- USB CDC on boot is enabled by default in this example project
- This default is mainly intended for native USB ESP32 boards such as common C3 and S3 dev boards
- Classic ESP32 boards that use an external USB-UART bridge may not need these flags
- You can remove or adjust the USB CDC flags in `platformio.ini` to match your hardware
- Build and upload the selected environment

Available environments:

- `basic_control`
- `get_position`
- `get_battery`
- `ts5001_full`
