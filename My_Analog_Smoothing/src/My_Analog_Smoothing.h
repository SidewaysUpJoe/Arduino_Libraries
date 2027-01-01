// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Analog_Smoothing.h, part of My_Analog_Smoothing (version in library.properties).
// My_Analog_Smoothing.h v1.2.0  2026-12-27
// History:
//   1.0.1  2026-11-29  Header added (UPD-111); code unchanged. Claude (Opus 5.5).
//   1.1.0  2026-12-27  Claude (Opus 5.6). Sketches written for 1.0.1 need no edits.
//          Added isValid(): updateSwitch() keeps the last position when a
//          reading fits none, and a sketch could not find that out.
//          The callback pointer starts empty: it had no starting value, so
//          updateSwitch() with no callback attached could crash.
//          Tolerance is 16 bits: with 8 bits it could not go above 255.
//          NUMBER_OF_READINGS is limited, see the .cpp.
//          Known, NOT changed: GET_DATA_VALUE(), see the .cpp.
//   1.2.0  2026-12-27  Claude (Opus 5.6), after reviews by Grok, ChatGPT, Qwen
//          and Perplexity. No public name, parameter or default changed.
//          isValid() now checks the position that was reported. In 1.1.0 any
//          known position counted, so it could say true for a wrong one.
//          Compiles where <string> is missing (Uno, Mega, Nano Every) and where
//          the board files define PIN (Uno R4).
//          Position numbers are 16 bits: position 129 and up were never reported.
//          Slow loops and GET_DATA_VALUE() fixed, see the .cpp.
//
#pragma once
#ifndef ANALOG_SMOOTHING_H
#define ANALOG_SMOOTHING_H

// 1.2.0: only where it exists. The library doesn't use it, and the Uno's compiler
// doesn't have it. Kept for sketches that got it through this file.
#if __has_include(<string>)
#include <string>
#endif
#include <Arduino.h> // Includes necessary Arduino core functions

// 1.2.0: the Uno R4 board files define a macro PIN, which broke "uint8_t PIN" below
#ifdef PIN
#undef PIN
#endif

typedef void (*SWITCH_CHANGED_CALLBACK)(float dataValue); // A function that gets the value of the new position (a float) and returns nothing

class ANALOG_SMOOTHING
{

  public:
    // PIN                 the analog pin
    // NUMBER_OF_READINGS  1 to 20, only for reading() and GET_DATA_VALUE()
    // useOverSampling     only for reading() and GET_DATA_VALUE(). It makes the
    //                     readings 4 times bigger, so readValues and tolerance must
    //                     be 4 times bigger too. updateSwitch() ignores it and needs
    //                     the normal readings.
    // lookUpIndex         how many positions
    // readValues          the reading at each position, at the board's ADC resolution
    // dataValues          the value to report for each position
    // tolerance           how far a reading may be off. Use less than half the
    //                     distance between two neighboring positions.
    ANALOG_SMOOTHING(uint8_t PIN, 
                      uint8_t  NUMBER_OF_READINGS, 
                      bool useOverSamplingPassed = false, 
                      uint8_t lookUpIndex = 0,
                      uint16_t * readValues = {}, 
                      float* dataValues = {}, 
                      uint16_t tolerance = 10) ; // 1.1.0: was uint8_t, which stopped at 255
    uint8_t PIN = 0; 
    volatile uint16_t LAST_READING = -666;
    volatile float SET_TO = -666;
    uint8_t NUMBER_OF_READINGS = 5;
    uint8_t LOOK_UP_TABLE_INDEX = 0;
    uint16_t * LOOK_UP_TABLE_READ_VALUES_ARRAY = {};
    float* LOOK_UP_TABLE_DATA_VALUES_ARRAY = {};
    uint16_t LOOK_UP_TABLE_TOLERANCE = 25; // 1.1.0: was uint8_t. max ADC counts from a target to count as a match
    volatile float CURRENT_DATA_VALUE = 0; // needs to be different value then 'SET_TO'
    void attach_SWITCH_CHANGED_CALLBACK(SWITCH_CHANGED_CALLBACK callback);
    int reading();
    void test();
    void begin();
    float GET_DATA_VALUE(bool debugPrint = false);
    void updateSwitch(bool debugPrint = false);

    // Added in 1.1.0, changed in 1.2.0. True while the switch still reads like the
    // position that was last reported.
    // Why: updateSwitch() reports only a NEW position. When the reading fits no
    // position it keeps the last one and says nothing, so the sketch could go on
    // using a position the switch had left.
    // Use: call updateSwitch() every loop(), then ask isValid().
    // False before the first position has settled, and once the reading has not
    // fitted the reported position for NOT_VALID_MS.
    // After a turn it stays true for up to about 0.1 s while the old position is
    // still reported, so a normal turn doesn't make it flicker.
    // Limit: a loose wire can happen to read like a real position.
    // 1.2.0, why: 1.1.0 asked if the reading fits ANY position. With the switch on a
    // new position but the reading hovering at its edge, the old position stayed
    // reported and this said true. It also said true again for 0.2 s after 49.7 days.
    bool isValid() { return stablePos >= 0 && !matchLost; }


  private:
    volatile uint16_t LAST_TEST = 0;
    static const uint8_t MAX_READINGS = 20; // 1.1.0: the size of READINGS, now also the limit for NUMBER_OF_READINGS
    volatile uint16_t READINGS[MAX_READINGS]; 
    uint8_t READING_INDEX = 0;          // the index of the current reading
    volatile uint32_t TOTAL = 0;            // the running total
    volatile uint16_t AVERAGE = 0;            // the average
    bool useOverSampling = false;
    // 1.1.0: starts empty. Without "= nullptr" it could hold any value, and
    // SWITCH_CHANGED() would then call a function that isn't there.
    SWITCH_CHANGED_CALLBACK _SWITCH_CHANGED_CALLBACK_FUNCTION = nullptr;
    void SWITCH_CHANGED(float dataValue);

    // https://claude.ai/chat/d9018445-d5ce-4f0d-a9c0-38f34b35cfb9
    const uint16_t SAMPLE_INTERVAL_MS = 2;    // how often to read the ADC
    const uint16_t DEBOUNCE_MS        = 40;   // position must be steady this long
    const uint8_t  FILTER_SHIFT       = 3;    // filter strength: 2=light, 4=heavy
    static const uint32_t NOT_VALID_MS = 200; // 1.1.0: for isValid(). Longer than a normal turn to the next position

    // ---- state ----
    // 1.2.0: the positions were int8_t, which stops at 127
    int16_t  stablePos    = -1;   // last accepted position (-1 = none yet)
    int16_t  candidatePos = -1;   // what we're currently seeing
    uint32_t candidateSince = 0;
    uint32_t lastSample   = 0;
    uint32_t lastMatch    = 0;    // 1.2.0: when the reading last fitted stablePos
    bool     matchLost    = false; // 1.2.0: it has not fitted for NOT_VALID_MS
    uint32_t lastPrint    = 0;
    uint32_t filteredX16;         // filtered value, scaled by 2^FILTER_SHIFT (8, not 16) for precision

    int16_t classify(uint16_t value);
    void onPositionChanged(int16_t newPos);

    
};

#endif // ANALOG_SMOOTHING_H

