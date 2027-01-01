// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Hand_Wheel.h, part of My_Hand_Wheel (version in library.properties).
// My_Hand_Wheel.h v1.0.0  2026-11-26  [A] date: the day the library came into the project; no date for 1.0.0 in any project file
// History:
//   1.0.0  2026-11-29  Header added (UPD-111); code unchanged. Claude (Opus 5.5).
//
#pragma once
#ifndef MY_HANDWHEEL_H
#define MY_HANDWHEEL_H

/*
This is updated code from clude.
Took my origenal code and asked clude to make it more effiect.

Pulse Encoder Hand Wheel
*/

#include <Arduino.h>
#include <digitalWriteFast.h>

typedef void (*HANDWHEEL_TURNED_CALLBACK)(bool CW);

template<pin_size_t PIN_A, pin_size_t PIN_B>
class MY_HANDWHEEL
{
  public:
    void begin()
    {
      _instance = this;
      pinMode(PIN_A, INPUT_PULLUP);
      pinMode(PIN_B, INPUT_PULLUP);

      _prevState = (digitalReadFast(PIN_A) << 1) | digitalReadFast(PIN_B);

      attachInterrupt(digitalPinToInterrupt(PIN_A), isr, CHANGE);
      attachInterrupt(digitalPinToInterrupt(PIN_B), isr, CHANGE);
    }

    void attach_HANDWHEEL_TURNED_CALLBACK(HANDWHEEL_TURNED_CALLBACK cb)
    {
      _callback = cb;
    }

    void HAND_WHEEL_CHECK()
    {
      if (!hwCHANGED) return;

      // Clear the flag first: if the ISR fires after this, it re-sets it
      // and we handle it on the next pass. 32-bit reads are atomic here.
      hwCHANGED = false;
      noInterrupts();
      int32_t ticks = encoderTicks;
      interrupts();

      int32_t pos   = ticks >> 2;
      int32_t delta = pos - pos_last;
      pos_last    = pos;
      pos_current = pos;

      if (_callback) {
        while (delta > 0) { _callback(true);  delta--; }
        while (delta < 0) { _callback(false); delta++; }
      }
    }

    void zero()
    {
        noInterrupts();
        encoderTicks = 0;
        interrupts();
        pos_last = 0;
        pos_current = 0;
        hwCHANGED = false;
    }

    int32_t pos_current = 0;
    volatile bool isActive = false;

  private:
    static void isr() { _instance->DoEncoder(); }

    void DoEncoder()
    {
      // Always sample and update state, even when inactive, so we never
      // resume from a stale _prevState.
      uint8_t curr = (digitalReadFast(PIN_A) << 1) | digitalReadFast(PIN_B);

      static const int8_t lookup_table[16] = {
         0, -1, +1,  0,   // prev = 00
        +1,  0,  0, -1,   // prev = 01
        -1,  0,  0, +1,   // prev = 10
         0, +1, -1,  0    // prev = 11
      };

      if (isActive) {
        int8_t step = lookup_table[(_prevState << 2) | curr];
        if (step) {
          encoderTicks += step;
          hwCHANGED = true;
        }
      }
      _prevState = curr;
    }

    static MY_HANDWHEEL* _instance;

    HANDWHEEL_TURNED_CALLBACK _callback = nullptr;
    int32_t pos_last = 0;
    uint8_t _prevState = 0;
    volatile bool    hwCHANGED = false;
    volatile int32_t encoderTicks = 0;
};

// Static member of a class template must be defined in the header
template<pin_size_t PIN_A, pin_size_t PIN_B>
MY_HANDWHEEL<PIN_A, PIN_B>* MY_HANDWHEEL<PIN_A, PIN_B>::_instance = nullptr;

#endif