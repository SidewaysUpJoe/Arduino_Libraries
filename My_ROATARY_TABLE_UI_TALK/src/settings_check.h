// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// settings_check.h, part of ROATARY_TABLE_UI_TALK (version in library.properties).
// settings_check.h v4.0.0  2026-11-27
// One check for the controller settings, used by the CrowPanel before it sends them and by the
// Giga when it receives them, so both refuse the same values (F-034).
// History:
//   2.1.0  2026-11-26  New file (UPD-035, F-034). Claude (Opus 5.5).
//
#pragma once
#ifndef SETTINGS_CHECK_H
#define SETTINGS_CHECK_H

#include <Arduino.h>
#include <stdio.h>
#ifndef SHARDED_WITH_LIB_H
#include "structs.h"
#endif

// Limits for CONTROLLER_SETTINGS. Each one comes from how the code uses the value.
// Table ratio: 0 is the "nothing saved" mark, and the Giga treats it as an error (SetShared()).
const uint32_t SETTINGS_MIN_TABLE_RATIO = 1;
// Microsteps: the Giga already replaces saved values under 400 (ReadFromMemory()).
const int32_t  SETTINGS_MIN_MICROSTEPS = 400;
// Steps per table turn (microsteps x ratio): settings travel to the Nano as a float, which holds
// whole numbers exactly only up to 2^24 = 16,777,216 [V] IEEE-754 single precision, 24-bit significand.
const uint32_t SETTINGS_MAX_STEPS_PER_TURN = 16777216UL;
// Max speed in steps/s: FastAccelStepper makes up to 200,000 steps/s on the ESP32
// [V] FastAccelStepper readme, read 2026-11-26 (PROJECT_Rotary_Table.md Sources).
const float    SETTINGS_MAX_SPEED = 200000.0f;
// Backlash steps: the Nano stores them in a uint8_t (My_ROATARY.h SharedData.BackLashSteps), so 255 is
// the most it can hold until F-027 changes the type.
const long     SETTINGS_MAX_BACKLASH_STEPS = 255;

// Checks the controller settings.
// Args: s = settings to check; why = buffer for the reason when a value is refused;
//       whyLen = size of why in bytes.
// Returns: true if every value is inside its limit; false with the first problem written to why.
inline bool CHECK_CONTROLLER_SETTINGS(const CONTROLLER_SETTINGS& s, char* why, size_t whyLen)
{
  if (s.TableRatio < SETTINGS_MIN_TABLE_RATIO) {
    snprintf(why, whyLen, "TABLE RATIO MUST BE 1 OR MORE");
    return false;
  }
  if (s.DriverMicroSteps < SETTINGS_MIN_MICROSTEPS) {
    snprintf(why, whyLen, "DRIVER MICRO STEPS MUST BE %ld OR MORE", (long)SETTINGS_MIN_MICROSTEPS);
    return false;
  }
  if ((uint64_t)s.DriverMicroSteps * (uint64_t)s.TableRatio > (uint64_t)SETTINGS_MAX_STEPS_PER_TURN) {
    snprintf(why, whyLen, "MICRO STEPS x TABLE RATIO\nMUST BE %lu OR LESS", (unsigned long)SETTINGS_MAX_STEPS_PER_TURN);
    return false;
  }
  if (!(s.FeedRateMultiplier > 0.0f)) {
    snprintf(why, whyLen, "FEED RATE MULTIPLIER MUST BE MORE THAN 0");
    return false;
  }
  if (!(s.AccelerationMultiplier > 0.0f)) {
    snprintf(why, whyLen, "ACCELERATION MULTIPLIER MUST BE MORE THAN 0");
    return false;
  }
  if (!(s.MaxSpeed > 0.0f) || s.MaxSpeed > SETTINGS_MAX_SPEED) {
    snprintf(why, whyLen, "MAX RAPID SPEED MUST BE\nMORE THAN 0 AND AT MOST %ld", (long)SETTINGS_MAX_SPEED);
    return false;
  }
  if (s.BackLashSteps < 0 || s.BackLashSteps > SETTINGS_MAX_BACKLASH_STEPS) {
    snprintf(why, whyLen, "BACKLASH STEPS MUST BE 0 TO %ld", (long)SETTINGS_MAX_BACKLASH_STEPS);
    return false;
  }
  return true;
}

#endif // SETTINGS_CHECK_H
