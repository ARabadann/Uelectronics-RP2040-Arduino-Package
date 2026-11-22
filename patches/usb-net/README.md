# USB network (NCM) patch for Windows 11

Since the September 2026 update (KB5124008), Windows 11's `usbncm.sys`
requires `wNdbInDivisor` / `wNdbOutDivisor` in the NCM NTB parameters to
be at least 4. TinyUSB hardcodes both to 1, so the USB network adapter
(`lwIP_USB_NCM`, e.g. the USBWebPanel example) fails with **Code 10**
(`STATUS_DEVICE_HARDWARE_ERROR`).

| File | Destination in the core |
|---|---|
| `pico-sdk/lib/tinyusb/src/class/net/ncm_device.c` | same path (built by `libraries/tusb-ncm`) |
| `libraries/Adafruit_TinyUSB_Arduino/src/class/net/ncm_device.c` | same path (Adafruit TinyUSB stack) |

Both are the 3.2.0 files with only the two divisors changed from 1 to 4,
which is spec-legal and what most NCM devices use. Fixed upstream in
TinyUSB by hathach/tinyusb#3914; reported to arduino-pico as
earlephilhower/arduino-pico#3649.

No `libpico.a` rebuild is needed: `ncm_device.c` is compiled from source
by `libraries/tusb-ncm` when a sketch uses the USB network.
