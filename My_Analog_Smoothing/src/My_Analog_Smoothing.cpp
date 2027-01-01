// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Analog_Smoothing  1.2.0  2026-12-27
// My_Analog_Smoothing.cpp v1.2.0  2026-12-27
// History:
//   1.0.1  2026-11-26  Constructor stores the pin argument in PIN (it stored the
//          readValues pointer before), F-004. Claude (Opus 5.5).
//   1.1.0  2026-12-27  Claude (Opus 5.6). Sketches written for 1.0.1 need no edits.
//          NUMBER_OF_READINGS is limited to 1 to 20: above 20, reading() wrote
//          past the end of READINGS; 0 made it divide by zero.
//          Tolerance is 16 bits, to match the .h.
//          Known, NOT changed: GET_DATA_VALUE() never matches a position whose
//          value is smaller than the tolerance, see the note there.
//   1.2.0  2026-12-27  Claude (Opus 5.6), after reviews by Grok, ChatGPT, Qwen
//          and Perplexity.
//          updateSwitch(): the filter follows the time that passed. In a slow
//          loop() it reported positions the switch was not on.
//          GET_DATA_VALUE(): a position near 0 is matched now (UPD-032).
//          isValid() needs lastMatch and matchLost, kept in updateSwitch().
//          Constructor: no crash without arrays; no pin reading on AVR boards.
//          reading(): the small-change limit works on 8-bit boards.
//          classify(): tolerance 65535 and positions above 128 work.
//
#include "My_Analog_Smoothing.h"

ANALOG_SMOOTHING::ANALOG_SMOOTHING(uint8_t pin, 
                                    uint8_t numberOfReadings, 
                                    bool useOverSamplingPassed, 
                                    uint8_t lookUpIndex,
                                    uint16_t* readValues, 
                                    float* dataValues, 
                                    uint16_t tolerance) // 1.1.0: was uint8_t, which stopped at 255
                                    : 
                                    PIN(pin),
                                    NUMBER_OF_READINGS(numberOfReadings),
                                    LOOK_UP_TABLE_INDEX(lookUpIndex), // 1.2.0: moved up, same order as the .h (compiler warning)
                                    useOverSampling(useOverSamplingPassed)
{

  // 1.1.0: READINGS has room for MAX_READINGS. A bigger number made reading()
  // write into other memory, and 0 made it divide by zero.
  if(this->NUMBER_OF_READINGS > MAX_READINGS) this->NUMBER_OF_READINGS = MAX_READINGS;
  if(this->NUMBER_OF_READINGS < 1) this->NUMBER_OF_READINGS = 1;

  // 1.2.0: without both arrays there is nothing to look up. Copying from an
  // array that isn't there crashed the board.
  if(readValues == nullptr || dataValues == nullptr) this->LOOK_UP_TABLE_INDEX = 0;

  if(this->LOOK_UP_TABLE_INDEX > 0)
  {
    
    delete[] this->LOOK_UP_TABLE_READ_VALUES_ARRAY;
    delete[] this->LOOK_UP_TABLE_DATA_VALUES_ARRAY;

    this->LOOK_UP_TABLE_READ_VALUES_ARRAY = new uint16_t[this->LOOK_UP_TABLE_INDEX];
    this->LOOK_UP_TABLE_DATA_VALUES_ARRAY = new float[this->LOOK_UP_TABLE_INDEX];

    for (uint8_t i = 0; i < this->LOOK_UP_TABLE_INDEX; i++) {
      this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i] = readValues[i]; 
      this->LOOK_UP_TABLE_DATA_VALUES_ARRAY[i] = dataValues[i]; 
    }

    this->LOOK_UP_TABLE_TOLERANCE = tolerance;
  }
  
  // https://docs.arduino.cc/built-in-examples/analog/Smoothing/
  for (int thisReading = 0; thisReading < MAX_READINGS; thisReading++)
  {
    this->READINGS[thisReading] = 0;
  }

  // No destructor on purpose: with one, a copied object would free these arrays
  // twice. Make switches once and keep them.

#ifdef __AVR__
  // 1.2.0: on an Uno a global object is made before the analog converter is on.
  // Reading it here hung a simulated Uno (Perplexity's test; no real Uno was
  // tried). The first updateSwitch() fills the filter.
  this->filteredX16 = 0;
#else
  this->begin();
#endif

}

void ANALOG_SMOOTHING::begin()
{
    this->filteredX16 = (uint32_t)analogRead(this->PIN) << this->FILTER_SHIFT;
}


int ANALOG_SMOOTHING::reading()
{

    // https://docs.arduino.cc/built-in-examples/analog/Smoothing/
    delay(1);  // delay in between reads for stability

    this->TOTAL = this->TOTAL - this->READINGS[this->READING_INDEX];

    if(!this->useOverSampling)
    {
      // read from the sensor:
      this->READINGS[this->READING_INDEX] = analogRead(this->PIN);
    }
    else
    {
      uint32_t sum = 0;
      for (int i = 0; i < 16; i++) { // Sum 16 samples for 2 extra bits
          sum += analogRead(this->PIN);
      }
      this->READINGS[this->READING_INDEX] = (sum >> 2);
    }

    // add the reading to the total:
    this->TOTAL = this->TOTAL + this->READINGS[this->READING_INDEX];
    // advance to the next position in the array:
    this->READING_INDEX = this->READING_INDEX + 1;

    // if we're at the end of the array...
    if (this->READING_INDEX >= this->NUMBER_OF_READINGS) {
      // ...wrap around to the beginning:
      this->READING_INDEX = 0;
    }

    // calculate the average:
    this->AVERAGE = this->TOTAL / this->NUMBER_OF_READINGS;

    // 1.2.0: (int) added. On 8-bit boards the result could not go below 0, so every
    // small rise counted as a big change.
    if(abs((int)this->LAST_TEST - (int)this->AVERAGE) > this->NUMBER_OF_READINGS){
      //Serial.print("potValMap ");
      //Serial.println(potValMap);
      this->LAST_TEST = this->AVERAGE;
    }

    return this->LAST_TEST;

}


void ANALOG_SMOOTHING::test()
{

    Serial.print("this->LOOK_UP_TABLE_INDEX = ");
    Serial.println(this->LOOK_UP_TABLE_INDEX);

    for (size_t i = 0; i < this->LOOK_UP_TABLE_INDEX; i++) {
      Serial.println(this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i]);
      Serial.println(this->LOOK_UP_TABLE_DATA_VALUES_ARRAY[i]); 
      Serial.println("");
    }
}


// For old sketches. New ones should use updateSwitch(): this has no debounce, so
// during a turn, and in the first calls after power-up, it can return the value of
// a position in between.
float ANALOG_SMOOTHING::GET_DATA_VALUE(bool debugPrint)
{

  int readingNow = this->reading();
  
  if(debugPrint)
  {
    Serial.print("reading: ");
    Serial.print(readingNow);
    Serial.print(" last: ");
    Serial.println(this->LAST_READING);
  }

  if(this->LAST_READING != readingNow)
  {
    this->LAST_READING = readingNow;

    // Fixed in 1.2.0 (UPD-032): "plus" and "minus" were uint16_t. When a position's
    // reading was smaller than the tolerance, "minus" went below 0 and wrapped to
    // about 65000, so that position never matched and the last value stayed.
    // Positions at or above the tolerance give the same answers as before.
    for (uint16_t i = 0; i < this->LOOK_UP_TABLE_INDEX; i++)
    {
      int32_t plus = ((int32_t)this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i] + this->LOOK_UP_TABLE_TOLERANCE);
      int32_t minus = ((int32_t)this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i] - this->LOOK_UP_TABLE_TOLERANCE);
      if (readingNow > minus && readingNow < plus) {
        this->CURRENT_DATA_VALUE = this->LOOK_UP_TABLE_DATA_VALUES_ARRAY[i];
        break;
      }
    }

  }

  return this->CURRENT_DATA_VALUE;

}

void ANALOG_SMOOTHING::attach_SWITCH_CHANGED_CALLBACK(SWITCH_CHANGED_CALLBACK callback) {
    this->_SWITCH_CHANGED_CALLBACK_FUNCTION = callback;
}
void ANALOG_SMOOTHING::SWITCH_CHANGED(float dataValue) {
    if (this->_SWITCH_CHANGED_CALLBACK_FUNCTION != nullptr) {
        // Call the function provided by the sketch
        this->_SWITCH_CHANGED_CALLBACK_FUNCTION(dataValue);
    }
}





// https://claude.ai/chat/d9018445-d5ce-4f0d-a9c0-38f34b35cfb9

// Returns index of the nearest expected value, or -1 if none is within TOLERANCE.
int16_t ANALOG_SMOOTHING::classify(uint16_t value) {
  int16_t best = -1;
  uint32_t bestDist = (uint32_t)this->LOOK_UP_TABLE_TOLERANCE + 1; // 1.2.0: 32 bits, 65535 + 1 became 0
  for (uint8_t i = 0; i < this->LOOK_UP_TABLE_INDEX; i++) {
    uint16_t d = (value > this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i]) ? value - this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i] : this->LOOK_UP_TABLE_READ_VALUES_ARRAY[i] - value;
    if (d < bestDist) {
      bestDist = d;
      best = i;
    }
  }
  return best;
}


// Called once each time the switch settles on a new position.
void ANALOG_SMOOTHING::onPositionChanged(int16_t newPos) {
  /* Serial.print("Position: ");
  Serial.print(newPos + 1);   // 1-8 for humans; use newPos (0-7) in code
  Serial.print(" : ");
  Serial.println(LOOK_UP_TABLE_DATA_VALUES_ARRAY[newPos]); */

  this->SET_TO = this->LOOK_UP_TABLE_DATA_VALUES_ARRAY[newPos];
  SWITCH_CHANGED(this->LOOK_UP_TABLE_DATA_VALUES_ARRAY[newPos]);
}


// Call every loop(). Never blocks.
void ANALOG_SMOOTHING::updateSwitch(bool debugPrint) {
  uint32_t now = millis();
  if (now - lastSample < this->SAMPLE_INTERVAL_MS) return;

  // 1.2.0: one filter step for every 2 ms that passed. It was one step per call,
  // so in a loop of 20 ms or more (less with positions close together), or after a
  // single 40 ms pause, the filter crept past the positions in between and
  // reported them. After 64 steps the filter has fully caught up.
  uint32_t steps = (now - lastSample) / this->SAMPLE_INTERVAL_MS;
  if (steps > 64) steps = 64;
  lastSample = now;

  uint16_t raw = analogRead(this->PIN);

  // Exponential moving average using integer math
  while (steps--)
  {
    this->filteredX16 = this->filteredX16 - (this->filteredX16 >> this->FILTER_SHIFT) + raw;
  }
  uint16_t filtered = this->filteredX16 >> this->FILTER_SHIFT;

  if (debugPrint && now - lastPrint >= 250) {
    lastPrint = now;
    Serial.print("raw=");      Serial.print(raw);
    Serial.print("  filtered="); Serial.println(filtered);
  }

  int16_t pos = classify(filtered);

  // 1.2.0, for isValid(): does the reading still fit the reported position?
  if (pos >= 0 && pos == stablePos)
  {
    lastMatch = now;
    matchLost = false;
  }
  else if (now - lastMatch >= NOT_VALID_MS)
  {
    matchLost = true;
  }

  // Restart the debounce timer whenever what we see changes
  if (pos != candidatePos) {
    candidatePos = pos;
    candidateSince = now;
    return;
  }

  // Accept it once it's been steady long enough (ignore invalid readings)
  if (candidatePos >= 0 &&
      candidatePos != stablePos &&
      now - candidateSince >= DEBOUNCE_MS)
  {
    stablePos = candidatePos;
    lastMatch = now;   // 1.2.0, before the callback, so isValid() is true in it
    matchLost = false;
    this->onPositionChanged(stablePos);
  }
}



