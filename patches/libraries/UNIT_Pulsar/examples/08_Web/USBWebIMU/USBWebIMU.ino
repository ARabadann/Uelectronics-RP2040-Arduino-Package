/*
  UNIT Electronics - Pulsar RP2350A
  USB Web IMU

  The Pulsar serves a web page that shows how the board is held: tilt
  or turn it and the board on the page moves the same way, with the
  live acceleration and rotation of the BMI270 motion sensor.

  Tilt (roll and pitch) comes from gravity, measured by the
  accelerometer. Turning the board flat on the table (yaw) does not
  change gravity, so yaw is added up from the gyroscope instead: it
  drifts slowly over time, so the page has a Center button to set it
  back to 0. Keep the board still for the first second after it
  starts, while it measures the gyroscope's offset.

  The Pulsar shows up on the computer as a USB network adapter.
  Nothing has to be installed: Windows 11, macOS and Linux have the
  driver built in (USB NCM).

    1. Upload the sketch and wait a few seconds.
    2. Open http://192.168.7.1 in the browser. Type the http:// part:
       some browsers try https:// first, which the Pulsar doesn't serve.

  The Pulsar gives the computer an address (192.168.7.16) through its
  own small DHCP server. It offers no gateway or DNS, so the computer
  keeps using its normal Internet connection.

  Requires the "SparkFun BMI270 Arduino Library" (Library Manager).

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#ifndef ARDUINO_UNIT_PULSAR_RP2350A
#error "This example is intended for the UNIT Pulsar RP2350A."
#endif

#include <Arduino.h>
#include <Wire.h>
#include <SparkFun_BMI270_Arduino_Library.h>
#include <NCMEthernetlwIP.h>
#include <WebServer.h>
#include "PanelDhcp.h"
#include "Page.h"

// Address of the Pulsar on the USB network
const IPAddress BOARD_IP(192, 168, 7, 1);
const IPAddress BOARD_MASK(255, 255, 255, 0);

NCMEthernetlwIP eth;
WebServer server(80);
panel_dhcp_t dhcp;
BMI270 imu;
bool imuOk = false;

// Latest reading, smoothed a little so the page does not shake
float ax, ay, az, gx, gy, gz;

// Yaw: rotation around Z, added up from the gyroscope (degrees)
float yaw = 0.0f;
float gzOffset = 0.0f;      // what the gyroscope reads when still
uint32_t lastReadUs = 0;

bool startImu() {
    return imu.beginI2C(BMI2_I2C_PRIM_ADDR, Wire) == BMI2_OK ||
           imu.beginI2C(BMI2_I2C_SEC_ADDR, Wire) == BMI2_OK;
}

// Average the Z rotation over a second while the board is still: any
// gyroscope reads a little even when still, and adding that up would
// turn the yaw steadily.
void measureGyroOffset() {

    float sum = 0.0f;
    int n = 0;

    for (int i = 0; i < 100; i++) {
        if (imu.getSensorData() == BMI2_OK) {
            sum += imu.data.gyroZ;
            n++;
        }
        delay(10);
    }

    gzOffset = n ? sum / n : 0.0f;
}

void readImu() {

    if (!imuOk || imu.getSensorData() != BMI2_OK) {
        return;
    }

    // Yaw = rotation speed x time, from the raw (unsmoothed) reading
    const uint32_t now = micros();
    if (lastReadUs != 0) {
        const float dt = (now - lastReadUs) / 1e6f;
        yaw += (imu.data.gyroZ - gzOffset) * dt;
        if (yaw > 180.0f) {
            yaw -= 360.0f;
        } else if (yaw < -180.0f) {
            yaw += 360.0f;
        }
    }
    lastReadUs = now;

    constexpr float K = 0.3f;   // 0..1: higher follows faster, lower is smoother
    ax += K * (imu.data.accelX - ax);
    ay += K * (imu.data.accelY - ay);
    az += K * (imu.data.accelZ - az);
    gx += K * (imu.data.gyroX - gx);
    gy += K * (imu.data.gyroY - gy);
    gz += K * (imu.data.gyroZ - gz);
}

// ============================================================
// Web pages
// ============================================================

uint32_t lastRequestMs = 0;

void handleRoot() {
    server.send(200, "text/html", PAGE);
}

// GET /imu : acceleration (g), rotation (deg/s) and the tilt angles
void handleImu() {

    const float roll = atan2f(ay, az) * 180.0f / PI;
    const float pitch = atan2f(-ax, sqrtf(ay * ay + az * az)) * 180.0f / PI;

    char json[220];
    snprintf(json, sizeof(json),
             "{\"ok\":%s,\"ax\":%.3f,\"ay\":%.3f,\"az\":%.3f,"
             "\"gx\":%.1f,\"gy\":%.1f,\"gz\":%.1f,\"roll\":%.1f,\"pitch\":%.1f,\"yaw\":%.1f}",
             imuOk ? "true" : "false", ax, ay, az, gx, gy, gz, roll, pitch, yaw);

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
    lastRequestMs = millis();
}

// POST /center : the current direction becomes yaw 0
void handleCenter() {
    yaw = 0.0f;
    server.send(200, "text/plain", "OK");
}

void handleNotFound() {
    server.send(404, "text/plain", "Not found");
}

// ============================================================
// Setup and loop
// ============================================================

void setup() {

    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(115200);

    Wire.setSDA(PIN_IMU_SDA);
    Wire.setSCL(PIN_IMU_SCL);
    Wire.begin();
    imuOk = startImu();
    if (imuOk) {
        measureGyroOffset();
    }

    // Fixed address: the Pulsar is the "router" of this tiny network
    eth.config(BOARD_IP, BOARD_IP, BOARD_MASK);

    if (!eth.begin()) {
        while (true) {
            Serial.println("USB network failed to start");
            digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
            delay(100);
        }
    }

    ip_addr_t ip;
    ip_addr_t mask;
    IP_ADDR4(&ip, 192, 168, 7, 1);
    IP_ADDR4(&mask, 255, 255, 255, 0);
    panel_dhcp_init(&dhcp, &ip, &mask, eth.getNetIf());

    server.on("/", handleRoot);
    server.on("/imu", handleImu);
    server.on("/center", HTTP_POST, handleCenter);
    server.onNotFound(handleNotFound);
    server.begin();
}

void loop() {

    server.handleClient();

    static uint32_t lastRead = 0;
    if (millis() - lastRead >= 10) {
        lastRead = millis();
        readImu();
    }

    // Built-in LED: on while the page is open, slow blink otherwise
    const bool pageOpen = millis() - lastRequestMs < 1000;
    digitalWrite(LED_BUILTIN, pageOpen || (millis() % 1000) < 100);

    static uint32_t lastReport = 0;
    if (millis() - lastReport >= 2000) {
        lastReport = millis();
        Serial.print("USB network ");
        Serial.print(eth.connected() ? "up" : "waiting");
        Serial.print("  open http://");
        Serial.print(eth.localIP());
        Serial.print("  imu=");
        Serial.println(imuOk ? "ok" : "NOT FOUND");
    }
}
