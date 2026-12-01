/*
  UNIT Electronics - Pulsar RP2350A
  USB Web Tuner

  A chromatic tuner with its own web page. The Pulsar shows up on the
  computer as a USB network adapter and serves the page itself: play a
  note (guitar, voice, whistle) near the board and the page shows the
  note, how many cents it is off, and the frequency. The three
  NeoPixels show it too: left = flat, middle = in tune, right = sharp.

  Nothing has to be installed: Windows 11, macOS and Linux have the
  USB network driver built in (USB NCM).

    1. Upload the sketch and wait a few seconds.
    2. Open http://192.168.7.1 in the browser. Type the http:// part:
       some browsers try https:// first, which the Pulsar doesn't serve.

  The Pulsar gives the computer an address (192.168.7.16) through its
  own small DHCP server. It offers no gateway or DNS, so the computer
  keeps using its normal Internet connection.

  Open the Serial Monitor at 115200 baud to see the status.

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#ifndef ARDUINO_UNIT_PULSAR_RP2350A
#error "This example is intended for the UNIT Pulsar RP2350A."
#endif

#include <Arduino.h>
#include <PDM.h>
#include <hardware/gpio.h>
#include <hardware/irq.h>
#include <NCMEthernetlwIP.h>
#include <WebServer.h>
#include <Adafruit_NeoPixel.h>
#include "PanelDhcp.h"
#include "Tuner.h"
#include "Page.h"

// ============================================================
// Configuration
// ============================================================

// Address of the Pulsar on the USB network
const IPAddress TUNER_IP(192, 168, 7, 1);
const IPAddress TUNER_MASK(255, 255, 255, 0);

// Microphone
constexpr uint32_t MIC_RATE = 16000;
constexpr int MIC_GAIN = 4;
constexpr bool INVERT_PDM_CLK = true;   // the Pulsar's mic is a RIGHT mic

// Tuner
constexpr uint32_t ANALYSE_EVERY_MS = 60;
constexpr float IN_TUNE_CENTS = 5.0f;   // within +-5 cents counts as in tune
constexpr uint32_t HOLD_MS = 400;       // keep showing a note this long after it stops

// NeoPixel brightness (0..255)
constexpr uint8_t LED_LEVEL = 40;

// ============================================================
// Network, web server and LEDs
// ============================================================

NCMEthernetlwIP eth;
WebServer server(80);
panel_dhcp_t dhcp;
Adafruit_NeoPixel pixels(NUM_NEOPIXEL, PIN_NEOPIXEL, NEO_GRB + NEO_KHZ800);

// ============================================================
// Microphone: the PDM interrupt keeps the latest samples in a ring
// ============================================================

constexpr uint32_t RING = 2 * Tuner::N;
int16_t ring[RING];
volatile uint32_t ringPos = 0;          // total samples written
volatile uint64_t levelSumSq = 0;
volatile uint32_t levelCount = 0;
bool micOk = false;

void onPdmData() {

    int16_t block[128];
    const int n = PDM.read(block, sizeof(block)) / sizeof(int16_t);

    uint32_t pos = ringPos;
    uint64_t s = 0;

    for (int i = 0; i < n; i++) {
        ring[pos % RING] = block[i];
        pos++;
        s += static_cast<uint64_t>(block[i] * block[i]);
    }

    ringPos = pos;
    levelSumSq = levelSumSq + s;
    levelCount = levelCount + n;
}

bool startMicrophone() {

    PDM.onReceive(onPdmData);
    PDM.setGain(MIC_GAIN);

    if (PDM.begin(1, MIC_RATE) != 1) {
        return false;
    }

    if (INVERT_PDM_CLK) {
        gpio_set_outover(PIN_MIC_CLK, GPIO_OVERRIDE_INVERT);
    }

    irq_set_priority(DMA_IRQ_0, PICO_HIGHEST_IRQ_PRIORITY);
    return true;
}

// ============================================================
// Tuner state
// ============================================================

float a4 = 440.0f;          // reference pitch, set from the page
float hz = 0.0f;            // last note heard, 0 = none
uint32_t heardMs = 0;
float lastHz[3];            // the last three readings, for a median

float median3(float a, float b, float c) {
    return max(min(a, b), min(max(a, b), c));
}

void analyse() {

    // Copy the newest N samples (oldest first)
    const uint32_t end = ringPos;
    for (uint32_t i = 0; i < Tuner::N; i++) {
        Tuner::samples[i] = ring[(end - Tuner::N + i) % RING];
    }

    const float f = Tuner::detect(MIC_RATE);

    if (f <= 0.0f) {
        if (millis() - heardMs > HOLD_MS) {
            hz = 0.0f;
            lastHz[0] = lastHz[1] = lastHz[2] = 0.0f;
        }
        return;
    }

    // The median of the last three readings drops single wrong
    // readings (an octave jump at the start of a note, for example)
    lastHz[0] = lastHz[1];
    lastHz[1] = lastHz[2];
    lastHz[2] = f;
    hz = lastHz[0] > 0.0f ? median3(lastHz[0], lastHz[1], lastHz[2]) : f;
    heardMs = millis();
}

// Left LED = flat, middle = in tune, right = sharp
void showOnLeds() {

    pixels.clear();

    if (hz > 0.0f) {
        const Tuner::Note n = Tuner::toNote(hz, a4);
        if (fabsf(n.cents) <= IN_TUNE_CENTS) {
            pixels.setPixelColor(1, pixels.Color(0, LED_LEVEL, 0));
        } else {
            // The further off, the brighter
            const uint8_t level = constrain(static_cast<int>(fabsf(n.cents) / 50.0f * LED_LEVEL) + 4, 4, LED_LEVEL);
            if (n.cents < 0) {
                pixels.setPixelColor(0, pixels.Color(0, 0, level));
            } else {
                pixels.setPixelColor(2, pixels.Color(level, 0, 0));
            }
        }
    }

    pixels.show();
}

// ============================================================
// Web pages
// ============================================================

uint32_t lastRequestMs = 0;

void handleRoot() {
    server.send(200, "text/html", PAGE);
}

// GET /tuner?a4=440 : the note being heard and the input level
void handleTuner() {

    if (server.hasArg("a4")) {
        a4 = constrain(server.arg("a4").toFloat(), 430.0f, 450.0f);
    }

    noInterrupts();
    const uint64_t sumSq = levelSumSq;
    const uint32_t count = levelCount;
    levelSumSq = 0;
    levelCount = 0;
    interrupts();

    const float rms = count ? sqrtf(static_cast<float>(sumSq) / count) / 32768.0f : 0.0f;
    const float levelDb = rms > 0.0f ? 20.0f * log10f(rms) : -90.0f;

    char json[160];

    if (hz > 0.0f) {
        const Tuner::Note n = Tuner::toNote(hz, a4);
        snprintf(json, sizeof(json),
                 "{\"hz\":%.2f,\"note\":\"%s\",\"octave\":%d,\"cents\":%.1f,\"a4\":%.0f,\"level\":%.1f,\"mic\":%s}",
                 hz, n.name, n.octave, n.cents, a4, levelDb, micOk ? "true" : "false");
    } else {
        snprintf(json, sizeof(json),
                 "{\"hz\":0,\"note\":\"\",\"octave\":0,\"cents\":0,\"a4\":%.0f,\"level\":%.1f,\"mic\":%s}",
                 a4, levelDb, micOk ? "true" : "false");
    }

    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", json);
    lastRequestMs = millis();
}

void handleNotFound() {
    server.send(404, "text/plain", "Not found");
}

// ============================================================
// Setup
// ============================================================

void setup() {

    pinMode(LED_BUILTIN, OUTPUT);
    Serial.begin(115200);

    pixels.begin();
    pixels.clear();
    pixels.show();

    micOk = startMicrophone();

    // Fixed address: the Pulsar is the "router" of this tiny network
    eth.config(TUNER_IP, TUNER_IP, TUNER_MASK);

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
    server.on("/tuner", handleTuner);
    server.onNotFound(handleNotFound);
    server.begin();
}

// ============================================================
// Loop
// ============================================================

void loop() {

    server.handleClient();

    static uint32_t lastAnalysis = 0;
    if (micOk && millis() - lastAnalysis >= ANALYSE_EVERY_MS) {
        lastAnalysis = millis();
        analyse();
        showOnLeds();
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
        Serial.print("  mic=");
        Serial.print(micOk ? "ok" : "FAILED");
        if (hz > 0.0f) {
            const Tuner::Note n = Tuner::toNote(hz, a4);
            Serial.printf("  note=%s%d %+.0f cents (%.1f Hz)", n.name, n.octave, n.cents, hz);
        }
        Serial.println();
    }
}
