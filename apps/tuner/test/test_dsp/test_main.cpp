#include <unity.h>
#include <stdio.h>
#include <vector>
#include "tuner_dsp.h"
using namespace tdsp;

static const float FS = 16000.0f;
static const int N = 1536;

static std::vector<float> synth(float f, float h2 = 0, float h3 = 0, float noise = 0, float phase = 0, float fund = 1.0f) {
  std::vector<float> x(N);
  unsigned s = 12345;
  for (int i = 0; i < N; i++) {
    float t = i / FS, w = 2 * (float)M_PI * f * t + phase;
    float v = fund * sinf(w) + h2 * sinf(2 * w + 0.7f) + h3 * sinf(3 * w + 1.9f);
    s = s * 1664525u + 1013904223u;
    float r = ((s >> 8) / (float)(1 << 24)) * 2 - 1;
    x[i] = 0.3f * v + noise * r;
  }
  return x;
}
static float cents(float a, float b) { return 1200.0f * log2f(a / b); }

static const float STR[6] = {82.41f, 110.0f, 146.83f, 196.0f, 246.94f, 329.63f};

void test_pure_sines_within_2_cents() {
  float worst = 0;
  for (int i = 0; i < 6; i++) {
    auto x = synth(STR[i]);
    Pitch p = yin(x.data(), N, FS, 70, 1000);
    TEST_ASSERT_TRUE(p.ok);
    float c = fabsf(cents(p.freq, STR[i])); if (c > worst) worst = c;
    printf("  sine %.2f Hz -> %.3f Hz (%.3f cents)\n", STR[i], p.freq, cents(p.freq, STR[i]));
    TEST_ASSERT_TRUE(c <= 2.0f);
  }
  printf("  worst error: %.3f cents\n", worst);
}

void test_harmonic_rich_and_noisy() {
  float worst = 0;
  for (int i = 0; i < 6; i++) {
    // strong 2nd/3rd harmonics (weak fundamental, like a real string) + noise, several phases
    for (int ph = 0; ph < 3; ph++) {
      auto x = synth(STR[i], 0.9f, 0.6f, 0.03f, ph * 1.1f, 0.7f);
      Pitch p = yin(x.data(), N, FS, 70, 1000);
      TEST_ASSERT_TRUE(p.ok);
      float c = fabsf(cents(p.freq, STR[i])); if (c > worst) worst = c;
      TEST_ASSERT_TRUE(c <= 2.0f);
    }
  }
  printf("  harmonic+noise worst error: %.3f cents\n", worst);
}

void test_detuned_values() {
  // 82.41 Hz flat by 20 cents and 329.63 sharp by 35 cents: sign and magnitude of the cents readout
  float f1 = 82.41f * powf(2, -20.0f / 1200), f2 = 329.63f * powf(2, 35.0f / 1200);
  auto x1 = synth(f1, 0.5f); auto x2 = synth(f2, 0.5f);
  Pitch p1 = yin(x1.data(), N, FS, 70, 1000), p2 = yin(x2.data(), N, FS, 70, 1000);
  int st[6] = {40, 45, 50, 55, 59, 64};
  Reading r1 = nearestString(p1.freq, st, 6, 440), r2 = nearestString(p2.freq, st, 6, 440);
  TEST_ASSERT_EQUAL_INT(0, r1.idx); TEST_ASSERT_EQUAL_INT(5, r2.idx);
  TEST_ASSERT_FLOAT_WITHIN(2.0f, -20.0f, r1.cents);
  TEST_ASSERT_FLOAT_WITHIN(2.0f, 35.0f, r2.cents);
  printf("  detuned: %.2f cents (want -20), %.2f cents (want +35)\n", r1.cents, r2.cents);
}

void test_silence_and_noise_rejected() {
  std::vector<float> z(N, 0.0f);
  TEST_ASSERT_FALSE(yin(z.data(), N, FS, 70, 1000).ok);
  auto nz = synth(100, 0, 0, 0.5f, 0, 0.0f);
  for (auto& v : nz) v -= 0;  // noise only (fund=0)
  Pitch p = yin(nz.data(), N, FS, 70, 1000);
  TEST_ASSERT_TRUE(!p.ok || p.conf < 0.8f);
}

void test_a4_calibration() {
  // A4 = 432: a 432 Hz tone is 0 cents on A4 (midi 69); with A4=440 it is about -31.8 cents
  auto x = synth(432.0f);
  Pitch p = yin(x.data(), N, FS, 70, 1000);
  Reading a = nearestNote(p.freq, 432), b = nearestNote(p.freq, 440);
  TEST_ASSERT_EQUAL_INT(69, a.midi); TEST_ASSERT_FLOAT_WITHIN(2.0f, 0.0f, a.cents);
  TEST_ASSERT_FLOAT_WITHIN(2.0f, -31.8f, b.cents);
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 440.0f, midiFreq(69, 440));
  TEST_ASSERT_FLOAT_WITHIN(0.01f, 82.407f, midiFreq(40, 440));
}

void test_tunings_and_parse() {
  char b[8];
  TEST_ASSERT_EQUAL_STRING("E2", noteName(40, b));
  TEST_ASSERT_EQUAL_STRING("C#4", noteName(61, b));
  TEST_ASSERT_EQUAL_INT(40, parseNote("E2")); TEST_ASSERT_EQUAL_INT(61, parseNote("C#4"));
  TEST_ASSERT_EQUAL_INT(58, parseNote("Bb3")); TEST_ASSERT_EQUAL_INT(58, parseNote("bb3"));
  TEST_ASSERT_EQUAL_INT(59, parseNote("b3")); TEST_ASSERT_EQUAL_INT(-1, parseNote("H2"));
  TEST_ASSERT_EQUAL_INT(-1, parseNote("E")); TEST_ASSERT_EQUAL_INT(-1, parseNote("E22"));
  int m[8];
  TEST_ASSERT_EQUAL_INT(6, parseTuning("D2 A2 D3 G3 A3 D4", m));
  TEST_ASSERT_EQUAL_INT(38, m[0]); TEST_ASSERT_EQUAL_INT(62, m[5]);
  TEST_ASSERT_EQUAL_INT(0, parseTuning("D2 A2 X3", m));
  TEST_ASSERT_EQUAL_INT(4, parseTuning("E1,A1,D2,G2", m));
  // builtin tunings: DADGAD / Drop D / Half-step
  TEST_ASSERT_EQUAL_INT(38, BUILTIN[2].midi[0]); TEST_ASSERT_EQUAL_INT(57, BUILTIN[2].midi[4]);
  TEST_ASSERT_EQUAL_INT(38, BUILTIN[1].midi[0]);
  for (int i = 0; i < 6; i++) TEST_ASSERT_EQUAL_INT(BUILTIN[0].midi[i] - 1, BUILTIN[5].midi[i]);
}

void test_open_e_tuning() {
  TEST_ASSERT_EQUAL_INT(7, N_BUILTIN);
  const Tuning& openE = BUILTIN[N_BUILTIN - 1];
  TEST_ASSERT_EQUAL_STRING("OPEN E", openE.name);
  TEST_ASSERT_EQUAL_INT(6, openE.n);
  const int expected[6] = {40, 47, 52, 56, 59, 64};
  for (int i = 0; i < 6; i++) {
    TEST_ASSERT_EQUAL_INT(expected[i], openE.midi[i]);
    Reading r = nearestString(midiFreq(expected[i], 440), openE.midi, openE.n, 440);
    TEST_ASSERT_EQUAL_INT(i, r.idx);
    TEST_ASSERT_FLOAT_WITHIN(0.01f, 0.0f, r.cents);
  }
}

void test_metronome_no_drift() {
  Metro m; m.setBpm(120); m.beats = 4; m.start(0);
  int clicks = 0, accents = 0; double last = -1, maxJit = 0;
  for (double t = 0; t <= 30000.0; t += 3) {   // 3 ms polling jitter
    int b = m.poll(t);
    if (b >= 0) { clicks++; if (b == 0) accents++; if (last >= 0) { double d = t - last - 500; if (fabs(d) > maxJit) maxJit = fabs(d); } last = t; }
  }
  printf("  metronome 120 BPM/30 s: %d clicks, %d accents, max interval jitter %.1f ms\n", clicks, accents, maxJit);
  TEST_ASSERT_EQUAL_INT(61, clicks);   // beats at 0,0.5,...,30.0 s
  TEST_ASSERT_EQUAL_INT(16, accents);  // every 4th: 0,4,...,60
  TEST_ASSERT_TRUE(maxJit <= 3.0);
}

void test_tap_tempo() {
  TapTempo tp;
  TEST_ASSERT_EQUAL_FLOAT(0, tp.tap(1000));
  float b = 0; double t = 1000;
  for (int i = 0; i < 5; i++) { t += 500; b = tp.tap(t + ((i & 1) ? 6 : -6)); }
  printf("  tap tempo (500 ms taps with +-6 ms jitter): %.2f BPM\n", b);
  TEST_ASSERT_FLOAT_WITHIN(2.0f, 120.0f, b);
  t += 5000; TEST_ASSERT_EQUAL_FLOAT(0, tp.tap(t));       // pause resets the series
  TEST_ASSERT_FLOAT_WITHIN(0.5f, 100.0f, tp.tap(t + 600));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_pure_sines_within_2_cents);
  RUN_TEST(test_harmonic_rich_and_noisy);
  RUN_TEST(test_detuned_values);
  RUN_TEST(test_silence_and_noise_rejected);
  RUN_TEST(test_a4_calibration);
  RUN_TEST(test_tunings_and_parse);
  RUN_TEST(test_open_e_tuning);
  RUN_TEST(test_metronome_no_drift);
  RUN_TEST(test_tap_tempo);
  return UNITY_END();
}
