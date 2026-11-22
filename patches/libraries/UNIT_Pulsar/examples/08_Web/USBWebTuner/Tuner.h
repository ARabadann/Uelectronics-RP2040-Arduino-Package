/*
  UNIT Electronics - Pulsar RP2350A
  USB Web Tuner: Tuner.h

  Author: Adrián Rabadán Ortiz
  Copyright (c) 2026 UNIT Electronics
  Released under the MIT License: you may copy, modify and use
  this example in your own projects, commercial or not.
*/

#pragma once

// ============================================================
// Pitch detection with YIN
// ============================================================
//
// YIN (de Cheveigné and Kawahara, 2002) compares the sound with a
// delayed copy of itself. The delay where both match best is one
// period of the note, so frequency = sample rate / delay.
//
// 1024 samples at 16 kHz (64 ms) cover notes from 70 Hz (below a
// guitar's low E, 82 Hz, and above mains hum) up to about 1400 Hz.
// One analysis takes 1-2 ms on the RP2350's floating point unit.
//

#include <Arduino.h>
#include <math.h>

namespace Tuner {

constexpr uint32_t N = 1024;          // samples analysed
constexpr uint32_t W = N / 2;         // comparison window
constexpr float MIN_HZ = 70.0f;       // above 50/60 Hz mains hum
constexpr float MAX_HZ = 1400.0f;
constexpr float THRESHOLD = 0.15f;    // lower = stricter
constexpr float MIN_RMS = 100.0f;     // quieter than this = silence

float samples[N];
float score[W];

// Returns the frequency in Hz, or 0 when there is no clear note.
// Works on samples[], which it modifies.
float detect(float sampleRate) {

    // Remove the DC offset and check there is something to hear
    float mean = 0.0f;
    for (uint32_t i = 0; i < N; i++) {
        mean += samples[i];
    }
    mean /= N;

    float power = 0.0f;
    for (uint32_t i = 0; i < N; i++) {
        samples[i] -= mean;
        power += samples[i] * samples[i];
    }

    if (sqrtf(power / N) < MIN_RMS) {
        return 0.0f;
    }

    uint32_t tauMin = static_cast<uint32_t>(sampleRate / MAX_HZ);
    uint32_t tauMax = static_cast<uint32_t>(sampleRate / MIN_HZ);
    if (tauMin < 2) {
        tauMin = 2;
    }
    if (tauMax > W - 2) {
        tauMax = W - 2;
    }

    // How different the sound is from itself delayed by tau samples,
    // normalised so that 0 = identical
    score[0] = 1.0f;
    float running = 0.0f;

    for (uint32_t tau = 1; tau <= tauMax + 1; tau++) {
        float sum = 0.0f;
        for (uint32_t j = 0; j < W; j++) {
            const float d = samples[j] - samples[j + tau];
            sum += d * d;
        }
        running += sum;
        score[tau] = running > 0.0f ? sum * tau / running : 1.0f;
    }

    // First delay under the threshold, followed down to its lowest point
    uint32_t best = 0;
    for (uint32_t tau = tauMin; tau <= tauMax; tau++) {
        if (score[tau] < THRESHOLD) {
            while (tau + 1 <= tauMax && score[tau + 1] < score[tau]) {
                tau++;
            }
            best = tau;
            break;
        }
    }

    if (best == 0) {
        return 0.0f;
    }

    // Refine between neighbouring delays (parabola through 3 points)
    const float a = score[best - 1];
    const float b = score[best];
    const float c = score[best + 1];
    const float den = a - 2.0f * b + c;
    const float shift = den != 0.0f ? 0.5f * (a - c) / den : 0.0f;

    return sampleRate / (best + shift);
}

// Nearest note to a frequency, and how many cents away it is
struct Note {
    const char *name = "";
    int octave = 0;
    float cents = 0.0f;
};

Note toNote(float hz, float a4) {

    static const char *NAMES[12] = {
        "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
    };

    Note n;
    const float midi = 69.0f + 12.0f * log2f(hz / a4);
    const int m = lroundf(midi);

    n.name = NAMES[((m % 12) + 12) % 12];
    n.octave = m / 12 - 1;
    n.cents = (midi - m) * 100.0f;
    return n;
}

} // namespace Tuner
