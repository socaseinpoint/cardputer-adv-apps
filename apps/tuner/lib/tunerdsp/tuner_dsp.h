// Pure DSP / music logic for the tuner. No Arduino dependencies: unit-tested on the host (env:native).
#pragma once
#include <math.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

namespace tdsp {

// ---------- pitch detection: YIN (de Cheveigne & Kawahara, 2002) ----------
struct Pitch { float freq; float conf; bool ok; };

static const int YIN_MAX_TAU = 512;

// x: n samples (n > tauMax + window). Returns frequency in Hz, ok=false if unvoiced.
inline Pitch yin(const float* x, int n, float fs, float fmin, float fmax, float thr = 0.15f) {
  Pitch r = {0, 0, false};
  int tauMax = (int)(fs / fmin); if (tauMax > YIN_MAX_TAU - 2) tauMax = YIN_MAX_TAU - 2;
  int tauMin = (int)(fs / fmax); if (tauMin < 2) tauMin = 2;
  int W = n - tauMax - 1;
  if (W < tauMax) return r;
  static float d[YIN_MAX_TAU + 1];
  // difference function d(tau) = sum_j (x[j]-x[j+tau])^2
  for (int tau = 1; tau <= tauMax + 1; tau++) {
    float s = 0;  // float on purpose: ESP32-S3 has a single-precision FPU only
    for (int j = 0; j < W; j++) { float a = x[j] - x[j + tau]; s += a * a; }
    d[tau] = s;
  }
  // cumulative mean normalised difference d'(tau)
  static float dn[YIN_MAX_TAU + 1];
  float run = 0; dn[0] = 1;
  for (int tau = 1; tau <= tauMax + 1; tau++) {
    run += d[tau];
    dn[tau] = run > 1e-9f ? d[tau] * tau / run : 1.0f;
  }
  int best = -1;
  for (int tau = tauMin; tau <= tauMax; tau++) {
    if (dn[tau] < thr) {
      while (tau + 1 <= tauMax && dn[tau + 1] < dn[tau]) tau++;
      best = tau; break;
    }
  }
  if (best < 0) {  // no dip under threshold: take global minimum, accept only if clearly periodic
    float m = 1e9; int mt = -1;
    for (int tau = tauMin; tau <= tauMax; tau++) if (dn[tau] < m) { m = dn[tau]; mt = tau; }
    if (mt < 0 || m > 0.3f) return r;
    best = mt;
  }
  // parabolic interpolation on d (smooth near the minimum), neighbours exist as tauMax+1 is computed
  float tauF = (float)best;
  if (best > 1) {
    float a = d[best - 1], b = d[best], c = d[best + 1];
    float den = a - 2 * b + c;
    if (fabsf(den) > 1e-12f) tauF = best + 0.5f * (a - c) / den;
  }
  r.freq = fs / tauF; r.conf = 1.0f - dn[best]; if (r.conf < 0) r.conf = 0; r.ok = true;
  return r;
}

inline float rms(const float* x, int n) {
  double s = 0; for (int i = 0; i < n; i++) s += (double)x[i] * x[i];
  return n ? (float)sqrt(s / n) : 0;
}

// ---------- notes ----------
inline float midiFreq(float midi, float a4) { return a4 * powf(2.0f, (midi - 69.0f) / 12.0f); }
inline float freqMidi(float f, float a4) { return 69.0f + 12.0f * log2f(f / a4); }
inline float centsBetween(float f, float target) { return 1200.0f * log2f(f / target); }

inline const char* noteName(int midi, char* buf /* >=5 */) {
  static const char* N[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
  int o = midi / 12 - 1; if (midi < 0) { o = -1; midi = 0; }
  snprintf(buf, 6, "%s%d", N[midi % 12], o);
  return buf;
}

// "E2", "F#3", "Bb3", "bb3", "b3" -> midi, or -1
inline int parseNote(const char* s) {
  if (!s || !*s) return -1;
  static const int base[7] = {9, 11, 0, 2, 4, 5, 7};  // A B C D E F G
  char c = (char)toupper((unsigned char)s[0]);
  if (c < 'A' || c > 'G') return -1;
  int m = base[c - 'A']; int i = 1;
  if (s[i] == '#') { m++; i++; }
  else if ((s[i] == 'b' || s[i] == 'B') && (s[i + 1] == '-' || isdigit((unsigned char)s[i + 1]))) { m--; i++; }
  bool neg = false; if (s[i] == '-') { neg = true; i++; }
  if (!isdigit((unsigned char)s[i])) return -1;
  int o = s[i] - '0'; if (neg) o = -o;
  if (s[i + 1]) return -1;
  int midi = (o + 1) * 12 + m;
  return (midi >= 12 && midi <= 108) ? midi : -1;
}

// "E2 A2 D3 G3 B3 E4" -> out[6] midi; returns count (0 if invalid). Accepts 1..8 strings.
inline int parseTuning(const char* s, int* out, int maxN = 8) {
  char tok[8]; int n = 0; const char* p = s;
  while (*p) {
    while (*p == ' ' || *p == ',') p++;
    if (!*p) break;
    int k = 0; while (*p && *p != ' ' && *p != ',' && k < 7) tok[k++] = *p++;
    if (*p && *p != ' ' && *p != ',') return 0;
    tok[k] = 0;
    int m = parseNote(tok); if (m < 0 || n >= maxN) return 0;
    out[n++] = m;
  }
  return n;
}

struct Tuning { const char* name; int n; int midi[8]; };
static const Tuning BUILTIN[] = {
  {"STANDARD",  6, {40, 45, 50, 55, 59, 64}},
  {"DROP D",    6, {38, 45, 50, 55, 59, 64}},
  {"DADGAD",    6, {38, 45, 50, 55, 57, 62}},
  {"OPEN G",    6, {38, 43, 50, 55, 59, 62}},
  {"OPEN D",    6, {38, 45, 50, 54, 57, 62}},
  {"HALF DOWN", 6, {39, 44, 49, 54, 58, 63}},
  {"OPEN E",    6, {40, 47, 52, 56, 59, 64}},
};
static const int N_BUILTIN = sizeof(BUILTIN) / sizeof(BUILTIN[0]);

struct Reading { int idx; int midi; float target; float cents; };  // idx = string number from the low one (0-based)

// Nearest string of a tuning (by pitch distance, log scale).
inline Reading nearestString(float f, const int* midi, int n, float a4) {
  Reading r = {0, midi[0], midiFreq((float)midi[0], a4), 0};
  float best = 1e9f;
  for (int i = 0; i < n; i++) {
    float t = midiFreq((float)midi[i], a4);
    float c = centsBetween(f, t);
    if (fabsf(c) < best) { best = fabsf(c); r.idx = i; r.midi = midi[i]; r.target = t; r.cents = c; }
  }
  return r;
}

// Chromatic nearest note.
inline Reading nearestNote(float f, float a4) {
  int m = (int)lroundf(freqMidi(f, a4));
  float t = midiFreq((float)m, a4);
  Reading r = {-1, m, t, centsBetween(f, t)};
  return r;
}

// ---------- metronome ----------
struct Metro {
  float bpm = 120; int beats = 4; bool running = false; int beat = 0;
  double nextMs = 0;
  void setBpm(float b) { bpm = b < 20 ? 20 : (b > 300 ? 300 : b); }
  void start(double nowMs) { running = true; beat = 0; nextMs = nowMs; }
  void stop() { running = false; }
  // call often; returns beat number (0 = accent) when a click is due, else -1. No drift: nextMs accumulates.
  int poll(double nowMs) {
    if (!running || nowMs < nextMs) return -1;
    int b = beat; beat = (beat + 1) % beats;
    nextMs += 60000.0 / bpm;
    if (nowMs - nextMs > 60000.0 / bpm) nextMs = nowMs + 60000.0 / bpm;  // fell far behind: resync
    return b;
  }
};

struct TapTempo {
  double t[6]; int n = 0;
  // returns bpm estimate, or 0 while fewer than 2 taps. A pause > 2 s starts a new series.
  float tap(double nowMs) {
    if (n > 0 && nowMs - t[n - 1] > 2000) n = 0;
    if (n == 6) { for (int i = 1; i < 6; i++) t[i - 1] = t[i]; n = 5; }
    t[n++] = nowMs;
    if (n < 2) return 0;
    double avg = (t[n - 1] - t[0]) / (n - 1);
    float b = (float)(60000.0 / avg);
    return b < 20 ? 20 : (b > 300 ? 300 : b);
  }
};

}  // namespace tdsp
