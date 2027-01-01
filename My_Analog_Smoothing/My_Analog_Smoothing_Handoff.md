# My_Analog_Smoothing: handoff

Library version 1.2.0. Written 2026-12-27 by Claude (Opus 5.6). Keep this file in the library folder, next to `library.properties`. The Arduino IDE ignores it.

**For an AI that continues this work:** read this file and both source files in full before you suggest changes. Check the SHA-256 values below first. If they differ, the code was changed after this file was written, so ask the owner. Nothing here is a command to change files.

## 1. What it is

An Arduino library, class `ANALOG_SMOOTHING`, that reads a rotary switch on one analog pin. A chain of resistors runs from the board's supply voltage (3.3 V on the Nano ESP32) to GND. Each switch position taps a different voltage, and the common ("sweeper") leg goes to the analog pin.

The owner uses it in several projects. **He can't edit the older ones.** They must keep compiling and working with every new version.

## 2. Files

| File | Version | Bytes | SHA-256 |
|---|---|---|---|
| `library.properties` | 1.2.0 | 137 | `1fbbcb7c5e520f812c5e9c12cf870c03abcf7d3575d9acde9d7c0ae6f1291f87` |
| `src/My_Analog_Smoothing.h` | 1.2.0 | 7084 | `1f8ef1e6fcbc67da587a2c42cf39216b69ec6ba0caef319483eb61ee5ba277ae` |
| `src/My_Analog_Smoothing.cpp` | 1.2.0 | 10876 | `28d2f116e221e21b93b4aadb471a0804de6992279d957ddc2dd9fdae0a903bb1` |

The library folder may also hold `My_Analog_Smoothing.code-workspace` (editor settings).

## 3. How to use it

```cpp
#include <My_Analog_Smoothing.h>

uint16_t readings[4] = {0, 1240, 2558, 4095};  // measured, at 12 bits
float values[4] = {1, 2, 3, 4};                // what to report

ANALOG_SMOOTHING *sw;

void onSwitch(float value) { /* runs once for each new position */ }

void setup() {
  analogReadResolution(12);  // before the switch is made; not on an Uno
  sw = new ANALOG_SMOOTHING(A0, 5, false, 4, readings, values, 250);
  sw->attach_SWITCH_CHANGED_CALLBACK(onSwitch);
}

void loop() {
  sw->updateSwitch();
  if (!sw->isValid()) { /* the switch is between positions, or a wire is off */ }
}
```

- **Measure the readings on the real board.** Calculated values can be too far off.
- **Tolerance:** less than half the distance between two neighboring readings.
- **More than one switch:** give each its own object and its own callback.
- **Make each switch once and keep it.** Don't copy or delete the objects.

## 4. What each function does

| Function | Use |
|---|---|
| `updateSwitch()` | Call it in every `loop()`. Never waits. Filters, waits 40 ms for a steady position, then calls the callback once |
| `isValid()` | True while the reading still fits the reported position. False before the first report, and after 0.2 s away from it |
| `attach_SWITCH_CHANGED_CALLBACK()` | Sets the function that gets the new value |
| `SET_TO` | The last reported value; -666 before the first report |
| `begin()` | Fills the filter with the present reading. The constructor does it too, except on AVR boards |
| `GET_DATA_VALUE()`, `reading()` | Old way, kept for old projects. Waits 1 ms per call and has no debounce |
| `test()` | Prints the position table |

## 5. Settings inside the library

| Name | Value | Meaning |
|---|---|---|
| `SAMPLE_INTERVAL_MS` | 2 | Time between readings, and of one filter step |
| `FILTER_SHIFT` | 3 | Filter strength (each step moves 1/8 of the way) |
| `DEBOUNCE_MS` | 40 | A position must be steady this long |
| `NOT_VALID_MS` | 200 | `isValid()` waits this long before it says false |

A turn is reported after about 65 to 82 ms in a fast loop.

## 6. History

| Version | Date | Change |
|---|---|---|
| 1.0.1 | 2026-11-26 | The constructor stores the pin (F-004) |
| 1.1.0 | 2026-12-27 | `isValid()` added; callback starts empty; tolerance is 16 bits; number of readings limited to 1 to 20 |
| 1.2.0 | 2026-12-27 | See below (UPD-031 and UPD-032 of the project Mach3_MPG_Pendant) |

**1.2.0, after reviews by Grok, ChatGPT, Qwen and Perplexity:**
1. The filter follows the time that passed. In 1.1.0, a loop of 20 ms or more, or one 40 ms pause, could report a position in between. With positions close together it could start at 6 ms (Perplexity's measurement).
2. `isValid()` checks the reported position. In 1.1.0 any known position counted, so it could stay true while the reported one was wrong.
3. `GET_DATA_VALUE()` finds a position whose reading is smaller than the tolerance.
4. No crash when a number of positions is given without arrays.
5. Tolerance 65535 and more than 128 positions work.
6. `<string>` is included only where it exists, a `PIN` macro is removed, and the pin isn't read in the constructor on AVR boards. This is for the Uno, Mega, Nano Every and Uno R4.
7. `reading()` ignores small rises on 8-bit boards, as it does on others.
8. Compiler warning and wrong comments fixed.

## 7. What old projects will notice

- No name, parameter order or default changed, so they need no edits.
- **Loops of 2 ms or less:** `updateSwitch()` acts exactly the same.
- **Slower loops:** the right position comes sooner, without wrong ones in between, and with a little less noise filtering.
- **Projects that use `GET_DATA_VALUE()`** with a position near 0: that position now returns its own value. Before, the last value stayed.
- **A tolerance above 255** was cut to a smaller number in 1.0.1 (300 became 44). Since 1.1.0 it is used as written.
- Nothing changes on a board until its sketch is compiled and uploaded again.

## 8. Decided: don't change these

| Idea | Why not |
|---|---|
| Add a destructor | A copied object frees the same memory twice, and arrays set by the sketch are freed wrongly. Both crashed in a test. Blocking copies stops some sketches from compiling |
| `isValid()` as `candidatePos == stablePos` (ChatGPT) | It flickers in normal turns and at the edge of a position: 253 changes in 3 seconds in a test |
| An on/off setting for the `GET_DATA_VALUE()` fix (Perplexity) | The old projects can't be edited to turn it on |
| Never read the pin in the constructor (Qwen) | Projects that don't call `begin()` would start later |
| Reset everything in `begin()` (Qwen) | An old project that calls it while running would act differently |
| Remove `delay(1)` or `volatile`, or make public members private | It could change old projects, for little gain |

## 9. Known limits

- A loose wire can read like a real position. Software can't always tell.
- For up to about 0.1 s after a turn, the old position is still reported and `isValid()` is still true.
- `GET_DATA_VALUE()` can return a position in between during a turn and in the first calls after power-up.
- `useOverSampling` makes readings 4 times bigger, only in `reading()` and `GET_DATA_VALUE()`. `updateSwitch()` ignores it. With a 16-bit ADC setting it overflows.
- `NUMBER_OF_READINGS` is public. Don't change it while running.
- The library doesn't set the ADC resolution. The readings in the table must match the board's setting.

## 10. Tests

| Test | Result |
|---|---|
| Test program in section 11, on a computer, with memory checks | Passed, 27 of 27 |
| Same input to 1.1.0 and 1.2.0, 2 simulated hours, loops of 1 to 2 ms | Passed, all 15288 reports identical |
| Logic tests of the pendant sketch 0.3.9 with this library | Passed, 226, 36, 27 and 18 |
| Compiled for the Nano ESP32, board packages 3.3.9 and 2.0.17 | Passed, no warnings from the library |
| Compiled for Uno, Mega, Nano Every, Uno R4, Giga R1, Nano 33 IoT, RP2350 | **Not tested with 1.2.0.** Perplexity reports that its own copy with nearly the same changes compiled for all of them |
| On a real board | **Not tested yet** |
| The owner's older projects | **Not tested** |

**Next:** test the pendant with the router off: both switches through all positions, stop between two positions, then the wheel in Mach3.

## 11. Test program

Needs only `g++`. Put both files in one folder and run:

```text
g++ -std=c++11 -Wall -I. -I<library folder>/src test.cpp <library folder>/src/My_Analog_Smoothing.cpp -o t
./t
```

It must end with `27 of 27 passed`. Keep these files out of the library's `src` folder: a second `Arduino.h` there would break real builds.

`Arduino.h`:

```cpp
// Stand-in for the Arduino core: a fake clock and a fake pin.
#pragma once
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
extern uint32_t T; extern int pinValue;
inline uint32_t millis() { return T; }
inline void delay(uint32_t ms) { T += ms; }
inline int analogRead(uint8_t) { return pinValue; }
struct FakeSerial { template <class X> void print(X) {} template <class X> void println(X) {} };
extern FakeSerial Serial;
```

`test.cpp`:

```cpp
// Computer test for My_Analog_Smoothing 1.2.0. No board needed.
#include "Arduino.h"
#include "My_Analog_Smoothing.h"
uint32_t T = 1000; int pinValue = 0; FakeSerial Serial;
uint16_t R[4] = {0, 1240, 2558, 4095}; float V[4] = {1, 2, 3, 4};
int calls; float got; bool validInCallback; ANALOG_SMOOTHING *now_ = nullptr;
void cb(float v) { calls++; got = v; if (now_) validInCallback = now_->isValid(); }
int failed = 0, all = 0;
void check(const char *name, bool ok) { all++; failed += !ok; printf("%s  %s\n", ok ? "ok    " : "FAILED", name); }
void run(ANALOG_SMOOTHING &s, int ms, int step) { for (int t = 0; t < ms; t += step) { T += step; s.updateSwitch(); } }
#define SW(s) ANALOG_SMOOTHING s(1, 5, false, 4, R, V, 250); s.attach_SWITCH_CHANGED_CALLBACK(cb)
int main() {
  char b[80];
  for (int step : {1, 2, 5, 10, 20, 30, 50, 100, 200}) {
    int bad = 0;
    for (int a = 0; a < 4; a++) for (int c = 0; c < 4; c++) if (a != c) {
      pinValue = R[a]; SW(s); run(s, 6000, step); calls = 0; pinValue = R[c]; run(s, 6000, step);
      bad += calls != 1 || got != V[c] || !s.isValid();
    }
    snprintf(b, 80, "12 turns, loop() takes %d ms: one right report each", step); check(b, bad == 0);
  }
  { int bad = 0;
    for (int a = 0; a < 4; a++) for (int c = 0; c < 4; c++) if (a != c) for (int o = 0; o <= 60; o += 2) {
      pinValue = R[a]; SW(s); run(s, 1000, 2); calls = 0; pinValue = R[c]; run(s, o, 2); run(s, 40, 40); run(s, 1000, 2); bad += calls != 1; }
    check("one 40 ms pause during a turn", bad == 0); }
  { pinValue = R[1]; SW(s); check("isValid() false before the first report", !s.isValid());
    now_ = &s; run(s, 500, 1); now_ = nullptr; check("isValid() true in the callback", validInCallback);
    calls = 0; pinValue = 1900; run(s, 150, 1); check("between positions, 0.15 s: still true", s.isValid());
    run(s, 150, 1); check("between positions, 0.3 s: false, no report", !s.isValid() && calls == 0);
    pinValue = R[1]; run(s, 100, 1); check("back again: true", s.isValid()); }
  { pinValue = R[1]; SW(s); run(s, 500, 1); long yes = 0;
    for (int i = 0; i < 20000; i++) { pinValue = (T / 30) % 2 ? 2328 : 2283; run(s, 1, 1); if (i > 1000) yes += s.isValid(); }
    check("hovering at the edge of another position: false", yes == 0); }
  { pinValue = R[1]; SW(s); run(s, 500, 1); int no = 0;
    for (int i = 0; i < 3000; i++) { pinValue = 1490 + (i * 37 % 81 - 40); run(s, 1, 1); no += !s.isValid(); }
    check("noise at the edge of its own position: stays true", no == 0); }
  { ANALOG_SMOOTHING s(1, 5); s.updateSwitch(); ANALOG_SMOOTHING t(1, 5, false, 4); run(t, 300, 1); check("no arrays, no callback: no crash", !t.isValid()); }
  { pinValue = 1240; ANALOG_SMOOTHING s(1, 5, false, 4, R, V, 65535); run(s, 300, 1); check("tolerance 65535", s.SET_TO == 2); }
  { static uint16_t r[200]; static float f[200]; for (int i = 0; i < 200; i++) { r[i] = i * 20; f[i] = i; }
    pinValue = r[199]; ANALOG_SMOOTHING s(1, 5, false, 200, r, f, 9); run(s, 300, 1); check("200 positions", s.SET_TO == 199); }
  { T = 0xFFFFFFFFu - 1050; pinValue = R[0]; SW(s); run(s, 1000, 1); calls = 0; pinValue = R[3]; run(s, 1000, 1);
    check("millis() rolls over during a turn", calls == 1 && got == 4 && s.isValid()); }
  { int bad = 0; for (int a = 0; a < 4; a++) { pinValue = R[a]; SW(s); float x = 0; for (int i = 0; i < 30; i++) x = s.GET_DATA_VALUE(); bad += x != V[a];
      pinValue = R[(a + 2) % 4]; for (int i = 0; i < 30; i++) x = s.GET_DATA_VALUE(); bad += x != V[(a + 2) % 4]; }
    check("GET_DATA_VALUE() finds every position", bad == 0); }
  for (int n : {0, 1, 20, 21, 255}) { pinValue = 1000; ANALOG_SMOOTHING s(1, n); int x = 0; for (int i = 0; i < 60; i++) x = s.reading(); snprintf(b, 80, "reading() with %d readings", n); check(b, abs(x - 1000) <= 20); }
  printf("%d of %d passed\n", all - failed, all); return failed != 0;
}
```
