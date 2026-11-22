/*
  UNIT Electronics - Pulsar RP2350A
  USB Card Reader

  The Pulsar becomes a USB microSD card reader: plug it into a
  computer and the card shows up as a removable drive. Copy, delete
  and rename files as usual. The card uses the fast 4-bit SDIO bus.

  NeoPixels:
    red, blinking     no card (it retries every 2 s, so you can insert one)
    green             drive ready
    blue              the computer is reading or writing

  Open the Serial Monitor at 115200 baud to see the transfer speed.

  Requires the SdUsbDrive library (Library Manager).

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#ifndef ARDUINO_UNIT_PULSAR_RP2350A
#error "This example is intended for the UNIT Pulsar RP2350A."
#endif

#include <SdUsbDrive.h>
#include <Adafruit_NeoPixel.h>

constexpr uint8_t LED_LEVEL = 30;   // NeoPixel brightness (0..255)

SdUsbDrive drive;
Adafruit_NeoPixel pixels(NUM_NEOPIXEL, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

bool startDrive() {
    return drive.begin(SdUsbDrive::sdio(PIN_SD_CLK, PIN_SD_CMD, PIN_SD_DAT0)) &&
           drive.shareWithHost();
}

void showStatus() {

    uint32_t color;

    if (!drive.cardPresent()) {
        color = (millis() % 400) < 200 ? pixels.Color(LED_LEVEL, 0, 0) : 0;
    } else if (drive.hostActive()) {
        color = pixels.Color(0, 0, LED_LEVEL);
    } else {
        color = pixels.Color(0, LED_LEVEL, 0);
    }

    static uint32_t shown = 1;   // anything but a real color, to draw once
    if (color != shown) {
        pixels.fill(color);
        pixels.show();
        shown = color;
    }
}

void report() {

    static uint32_t lastMs = 0;
    static uint64_t lastRead = 0;
    static uint64_t lastWritten = 0;

    const uint32_t now = millis();
    if (now - lastMs < 2000) {
        return;
    }

    const float seconds = (now - lastMs) / 1000.0f;
    const uint64_t r = drive.bytesRead();
    const uint64_t w = drive.bytesWritten();

    Serial.printf("card %s | computer %s | read %.0f KB/s | write %.0f KB/s\n",
                  drive.cardPresent() ? "ok" : "missing",
                  drive.hostEjected() ? "ejected" :
                  drive.hostMounted() ? "mounted" : "-",
                  (r - lastRead) / 1024.0f / seconds,
                  (w - lastWritten) / 1024.0f / seconds);

    lastMs = now;
    lastRead = r;
    lastWritten = w;
}

void setup() {

    pixels.begin();
    pixels.clear();
    pixels.show();

    // Name shown by the computer for the drive
    drive.setIdentity("UNIT", "Pulsar microSD");

    // Start the drive before anything else: adding it reconnects USB
    startDrive();

    Serial.begin(115200);
}

void loop() {

    static uint32_t lastRetry = 0;

    if (!drive.cardPresent() && millis() - lastRetry > 2000) {
        lastRetry = millis();
        if (startDrive()) {
            Serial.println("Card found");
        }
    }

    showStatus();
    report();
}
