/*
  UNIT Electronics - Pulsar RP2350A
  IMU Serial

  Reads the on-board BMI270 motion sensor: acceleration (in g) and
  rotation speed (in degrees per second) on the X, Y and Z axes.

  Open Tools > Serial Plotter at 115200 baud and move the board to see
  the six curves. Lying flat and still, Z shows about 1 g (gravity;
  the sign depends on which side faces up) and the rest stay near 0.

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

BMI270 imu;

// The BMI270 answers on 0x68 or 0x69, depending on how its address pin
// is wired; try both.
bool startImu() {
    return imu.beginI2C(BMI2_I2C_PRIM_ADDR, Wire) == BMI2_OK ||
           imu.beginI2C(BMI2_I2C_SEC_ADDR, Wire) == BMI2_OK;
}

void setup() {

    Serial.begin(115200);

    // The IMU is on the board's main I2C bus (Wire: SDA D18, SCL D19)
    Wire.setSDA(PIN_IMU_SDA);
    Wire.setSCL(PIN_IMU_SCL);
    Wire.begin();

    while (!startImu()) {
        Serial.println("BMI270 not found, retrying...");
        delay(1000);
    }
}

void loop() {

    if (imu.getSensorData() == BMI2_OK) {
        // "name:value" pairs, one line per reading, for the Serial Plotter
        Serial.printf("ax:%.3f ay:%.3f az:%.3f gx:%.1f gy:%.1f gz:%.1f\n",
                      imu.data.accelX, imu.data.accelY, imu.data.accelZ,
                      imu.data.gyroX, imu.data.gyroY, imu.data.gyroZ);
    }

    delay(20);   // 50 readings per second
}
