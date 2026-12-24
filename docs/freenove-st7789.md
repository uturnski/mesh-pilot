# Freenove 2.8-inch ST7789 (experimental)

This branch adds an independent build target for the Freenove FNK0103B /
E32R28T-1-style original ESP32-WROOM-32E board, assumed to have 4 MiB flash,
ST7789 LCD and XPT2046 resistive touch. The PCB markings alone do not prove the
LCD controller. The existing ILI9341 and 3.5-inch targets are unchanged.

## Build

```sh
pio run -e freenove_st7789
```

The default environment remains `e32r28t`. Use the explicit environment for
this device. The branch uses upstream's pinned dependencies and huge_app
partition layout; the display is 320 x 240 landscape.

| Function | GPIO |
|---|---|
| LCD MOSI / MISO / SCLK | 13 / 12 / 14 |
| LCD CS / DC | 15 / 2 |
| LCD reset | EN (no separate GPIO) |
| LCD backlight | 21, active high |
| Touch MOSI / MISO / SCLK | 32 / 39 / 25 |
| Touch CS / IRQ | 33 / 36 |

LCD: ST7789, BGR, inversion off, 27 MHz write SPI. The LCD and touch use
separate ESP32 SPI controllers with the existing Mesh Pilot pin mapping.
Touch calibration and the existing PWM brightness controls are unchanged.
The USB serial boot banner identifies the Freenove profile at 115200 baud.

## Before flashing

- Confirm 4 MiB flash and back up the complete existing flash.
- Do not use the original ILI9341 installer for this profile.
- For a first installation, use PlatformIO to upload all required built
  components using the actual USB serial port, e.g.
  `pio run -e freenove_st7789 -t upload --upload-port COM5`.
  This can replace existing firmware/data.
- An application-only image belongs at 0x10000 **only** if the installed
  partition table is known to match Mesh Pilot's huge_app layout.
- Pair with a Heltec V3 running MeshCore BLE companion firmware. The Heltec
  itself does not need a custom firmware change. Disconnect other BLE clients
  before pairing. Do not enable any automatic RF replies during initial tests.

## Hardware validation (pending)

1. Check the startup banner and screen geometry, red/green/blue colors,
   inversion and brightness.
2. Complete the three-point touch calibration; verify all corners and a
   drag gesture. If orientation or colors are wrong, capture serial output
   and describe the display before changing more settings.
3. Confirm BLE scan, pairing, contact loading, battery and local RX activity.
4. Verify automatic reconnection and power cycles. Only send an intentional
   test message when ready.

The existing radio protocol, UI layout and features are unchanged. The display
profile is based on the prior ST7789 configuration, not a new on-device
verification. A successful compile will not establish hardware compatibility.

## Continuous integration

Pushes to the Freenove branch initiate the firmware build matrix. In GitHub
Actions, select the completed run and download the `mesh-pilot-freenove_st7789`
artifact only after the build succeeds. It contains separate bootloader,
partition-table and application binaries, not a merged flash image.
