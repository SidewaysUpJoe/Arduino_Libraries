// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Buttons.h (version in library.properties).
// My_Buttons.h v1.3.0  2026-11-28
// History:
//   1.1.0  2026-11-27  waitRelease: one press, one action for CHECK_IF_PUSHED() (UPD-079). Claude (Opus 5.5).
//   1.2.0  2026-11-28  Cancel counts debounced presses (UPD-080): cancelRawSinceMs, cancelPressCounted,
//          CANCEL_DEBOUNCE_MS; TIMES_PUSHED now holds presses. Claude (Opus 5.5).
//   1.3.0  2026-11-28  The 3-press cancel no longer beeps; BUZZER_PIN is no longer used (UPD-090, F-037).
//          Claude (Opus 5.5).
//
#pragma once
#ifndef MY_BUTTON_H
#define MY_BUTTON_H

#include <string>
#include <Arduino.h> // Includes necessary Arduino core functions
#include <digitalWriteFast.h>

typedef void (*CANCEL_CALLBACK)(); // A function pointer type that takes no arguments and returns void


class BUTTONS {
  public:
    // Constructor (called when an object is created)
    BUTTONS(uint8_t pin, int delay = 0, uint8_t buzzer_pin = 0, uint8_t blink_pin = 0);
    bool CHECK_IF_PUSHED();
    bool CHECK_IF_HELD_DOWN();
    bool CHECK_ON();
    void BLINK_TURN_OFF();
    void SET_DELAY(int delay);
    void RESET();

    uint8_t PIN = 0; 
    uint8_t analogPin = 0; 
    volatile bool PUSHED = false;
    volatile bool ACTIVE = false;
    volatile int DELAY = 0; // SECONDS
    volatile bool BLINK = false;
    uint8_t BLINK_PIN = 0;
    uint8_t BUZZER_PIN = 0;
    void attach_CANCEL_CALLBACK(CANCEL_CALLBACK callback);

    private:
      void CANCEL();
      CANCEL_CALLBACK _CANCEL_CALLBACK_FUNCTION;
      void BLINK_CHECK();
      volatile int COUNTER = 0;
      volatile uint8_t TIMES_PUSHED = 0;
      volatile uint8_t buttonLastState = 0;
      unsigned long blinkPreviousMillis = 0;
      volatile uint32_t cancelTimeTest_Last = 0;
      int blinkPinState = LOW;
      // UPD-079: CHECK_IF_PUSHED() fired for this press; it fires again only after the button is read released.
      bool waitRelease = false;
      // UPD-080: millis() when the pin last changed, and whether the current press was already counted.
      uint32_t cancelRawSinceMs = 0;
      bool cancelPressCounted = false;
      // [A] 20 ms steady before a press or release counts: longer than typical contact bounce; check on the bench.
      static const uint32_t CANCEL_DEBOUNCE_MS = 20;
      unsigned long blinkInterval = 300; // Interval (milliseconds)

};

#endif

