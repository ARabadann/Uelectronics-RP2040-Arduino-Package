# UNIT Pulsar RP2350A Examples v1.4.0

Included examples:

- 01_Basics/Blink
- 01_Basics/Serial2
- 01_Basics/AnalogRead
- 02_NeoPixel/NeoPixelEffects
- 03_I2C/I2CScanner
- 03_I2C/QWIICScanner
- 04_Microphone/USBMicrophone
- 04_Microphone/USBMicrophoneTone
- 05_Recorder/VoiceRecorder
- 06_MicroSD/MicroSD_ReadWrite
- 06_MicroSD/USBCardReader (new in 1.4.0)
- 07_PSRAM/PSRAM_Test
- 08_Web/USBWebTuner (new in 1.4.0)
- 08_Web/USBWebIMU (new in 1.4.0)
- 09_IMU/IMU_Serial (new in 1.4.0)
- 09_IMU/BubbleLevel (new in 1.4.0)

Notes:
- NeoPixelEffects, USBCardReader, USBWebTuner and BubbleLevel use the
  Adafruit NeoPixel library.
- USBMicrophone turns the board into a driverless USB microphone
  (on-board ICS-41350 PDM mic). The computer selects 16, 24, 44.1 or 48 kHz
  and sets the input level (-20 dB .. +30 dB).
- USBMicrophoneTone sends a 1 kHz test tone through the same USB path.
- VoiceRecorder records the microphone to microSD as WAV files, buffered
  in PSRAM. BOOT: short = rec/stop, double = marker, hold 2 s = sleep.
  NeoPixels show the level and status; an optional battery divider can
  be enabled in the sketch.
- MicroSD_ReadWrite uses Arduino-Pico SDIO mode.
- USBCardReader turns the board into a USB microSD card reader. It needs
  the SdUsbDrive library.
- USBWebTuner and USBWebIMU make the board a USB network adapter with its
  own web page at http://192.168.7.1 (no driver needed on Windows 11,
  macOS or Linux): a chromatic tuner with the on-board microphone, and a
  live view of the BMI270 motion sensor.
- IMU_Serial, BubbleLevel and USBWebIMU need the SparkFun BMI270 Arduino
  Library.
- Examples are intended for the UNIT Pulsar RP2350A board definition.
