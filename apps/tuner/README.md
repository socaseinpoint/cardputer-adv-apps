# tuner

Guitar tuner and metronome for the M5Stack Cardputer ADV, using the built-in microphone.

* Pitch detection is **YIN** (cumulative mean normalised difference with parabolic interpolation), not a bare FFT peak. 16 kHz mic, 1536-sample window, 70 Hz to 1 kHz.
* Big note name, string number, frequency and a cents scale with a needle. The needle and note turn orange when within 3 cents.
* Tunings: Standard, Drop D, DADGAD, Open G, Open D, Half-step down, Open E, plus up to 4 custom tunings saved in NVS.
* A4 calibration 432 to 446 Hz, saved in NVS.
* Metronome: BPM from the keyboard, tap tempo on BtnA, accent on the first beat, 1 to 8 beats per bar.

## Controls

Tuner:

| Key | Action |
| --- | --- |
| `,` / `/` (left / right) | previous / next tuning |
| `;` / `.` (up / down) | A4 +1 / -1 Hz |
| `[` / `]` | lower / raise the input gate (sensitivity) |
| `n` | enter a custom tuning, low to high, e.g. `D2 A2 D3 G3 A3 D4`, then Enter (`` ` `` cancels) |
| `x` | delete the selected custom tuning |
| BtnA | hold the reading |
| Tab | switch to the metronome |

Metronome:

| Key | Action |
| --- | --- |
| Space | start / stop |
| BtnA | tap tempo (average of the last taps, a pause over 2 s starts a new series) |
| digits + Enter | set BPM (20 to 300) |
| `,` `/` | BPM -1 / +1 |
| `;` `.` | BPM +10 / -10 |
| `b` | beats per bar (1 to 8) |
| Tab | back to the tuner |

The microphone and speaker share the I2S bus, so the tuner listens only in tuner mode. Microphone gain: launcher **s** Settings -> Microphone (default 2.5x the old fixed gain).

## Build

```sh
pio run                    # firmware, env cardputer-adv
pio run -t upload          # flash over USB
pio test -e native         # host tests of the DSP code
```

DSP and music logic is in `lib/tunerdsp/tuner_dsp.h` (no Arduino dependencies). The tests use synthetic signals: the six standard open strings (82.41, 110, 146.83, 196, 246.94, 329.63 Hz) are detected within 2 cents, also with strong harmonics and noise; the metronome and tap tempo are checked for drift.

## Setup notes

If the tuner reacts to room noise or does not react to a quiet string, change the gate with `[` / `]` (saved). Settings live in NVS namespace `tuner`. If you had selected a custom tuning before Open E was added, use the left/right keys to reselect it; the new preset shifts custom tuning indices by one.
