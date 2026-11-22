/*
  UNIT Electronics - Pulsar RP2350A
  Bubble Level

  A spirit level with the three NeoPixels. Tilt the board along the
  row of LEDs: the light moves to the side that is higher, like the
  bubble in a level, and turns green in the middle when the board is
  level (within LEVEL_DEGREES).

  The BMI270 measures gravity; the tilt angle comes from how much of
  it falls on the X axis.

  Open the Serial Monitor at 115200 baud to see the angles.

  Requires the "SparkFun BMI270 Arduino Library" (Library Manager).

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#ifndef ARDUINO_UNIT_PULSAR_RP2350A
#error "This example is intended for the UNIT Pulsar RP2350A."
#endif

#include <Wire.h>
#include <SparkFun_BMI270_Arduino_Library.h>
#include <Adafruit_NeoPixel.h>

constexpr float LEVEL_DEGREES = 2.0f;   // this close to 0 counts as level
constexpr float FULL_DEGREES = 20.0f;   // tilt that moves the light all the way
constexpr bool FLIP = false;            // swap sides if the light goes the wrong way
constexpr uint8_t LED_LEVEL = 40;       // NeoPixel brightness (0..255)

BMI270 imu;
Adafruit_NeoPixel pixels(NUM_NEOPIXEL, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

bool startImu() {
    return imu.beginI2C(BMI2_I2C_PRIM_ADDR, Wire) == BMI2_OK ||
           imu.beginI2C(BMI2_I2C_SEC_ADDR, Wire) == BMI2_OK;
}

void setup() {

    Serial.begin(115200);

    pixels.begin();
    pixels.clear();
    pixels.show();

    Wire.setSDA(PIN_IMU_SDA);
    Wire.setSCL(PIN_IMU_SCL);
    Wire.begin();

    while (!startImu()) {
        Serial.println("BMI270 not found, retrying...");
        pixels.setPixelColor(1, (millis() / 250) % 2 ? pixels.Color(LED_LEVEL, 0, 0) : 0);
        pixels.show();
        delay(1000);
    }
}

void loop() {

    if (imu.getSensorData() != BMI2_OK) {
        return;
    }

    const float ax = imu.data.accelX;
    const float ay = imu.data.accelY;
    const float az = imu.data.accelZ;

    // Tilt along X (the row of LEDs) and along Y, in degrees
    float tiltX = atan2f(ax, sqrtf(ay * ay + az * az)) * 180.0f / PI;
    const float tiltY = atan2f(ay, sqrtf(ax * ax + az * az)) * 180.0f / PI;

    if (FLIP) {
        tiltX = -tiltX;
    }

    pixels.clear();

    if (fabsf(tiltX) <= LEVEL_DEGREES) {
        // Level: the middle LED in green
        pixels.setPixelColor(1, pixels.Color(0, LED_LEVEL, 0));
    } else {
        // The "bubble" goes to the higher side, brighter the more it tilts
        const float amount = constrain(fabsf(tiltX) / FULL_DEGREES, 0.0f, 1.0f);
        const uint8_t outer = 4 + amount * (LED_LEVEL - 4);
        const uint8_t middle = (1.0f - amount) * LED_LEVEL / 2;
        const int side = tiltX < 0 ? 0 : 2;

        pixels.setPixelColor(side, pixels.Color(outer, outer / 2, 0));
        pixels.setPixelColor(1, pixels.Color(middle, middle / 2, 0));
    }

    pixels.show();

    static uint32_t lastPrint = 0;
    if (millis() - lastPrint >= 250) {
        lastPrint = millis();
        Serial.printf("tilt X %+5.1f deg   tilt Y %+5.1f deg%s\n",
                      tiltX, tiltY, fabsf(tiltX) <= LEVEL_DEGREES ? "   level" : "");
    }

    delay(20);
}
