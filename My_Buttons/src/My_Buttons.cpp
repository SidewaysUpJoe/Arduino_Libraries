// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_Buttons.cpp (version in library.properties).
// My_Buttons.cpp v1.3.0  2026-11-28
// History:
//   1.1.0  2026-11-27  One press, one action (UPD-079, D-046): once CHECK_IF_PUSHED() has returned true, it
//          returns false until the button has been read released, even if the sketch clears ACTIVE while
//          the button is still held. Hold times, the 3-press cancel and CHECK_IF_HELD_DOWN() are unchanged.
//          Claude (Opus 5.5).
//   1.2.0  2026-11-28  The 3-press cancel counts real presses (UPD-080, F-042): a press counts after
//          CANCEL_DEBOUNCE_MS steady LOW, the next after the same steady HIGH, so bounce can't add presses;
//          3 presses are needed (was more than 5 pin changes) within 3500 ms of the first press (was a fixed
//          3.5 s clock). The press that starts a cycle is not counted. Claude (Opus 5.5).
//   1.3.0  2026-11-28  The 3-press cancel no longer beeps (tone and two delay(250)): the cancel callback runs
//          at once, so the stop is sent first (UPD-090, F-037). buzzer_pin is no longer used. Claude (Opus 5.5).
//
#include "My_Buttons.h"


/**
 * @brief IF 'attach_CANCEL_CALLBACK()' USED
 * 
 * THREE QUICK BUTTON PRESSES WILL CANCEL
 * @param pin Pin Number
 * @param delay Seconds: How long button needs to be pushed before its triggered
 * @param buzzer_pin Not used since 1.3.0 (UPD-090); kept so existing sketches still compile
 * @param blink_pin Optional
 */
BUTTONS::BUTTONS(uint8_t pin, int delay, uint8_t buzzer_pin, uint8_t blink_pin)
{

  this->PIN = pin;
  this->DELAY = delay;
  this->BLINK_PIN = blink_pin;
  this->BUZZER_PIN = buzzer_pin;

  pinMode(this->PIN, INPUT_PULLUP);

  if(this->BLINK_PIN != 0)
  {
    analogWrite(this->BLINK_PIN, 0);
  }
  
}


/**
 * @brief attach_CANCEL_CALLBACK()
 * 
 * FUNCTION TO CALL WHEN BUTTON GETS THREES QUICK PRESSES
 * 
 * 
 */
void BUTTONS::attach_CANCEL_CALLBACK(CANCEL_CALLBACK callback) {
    this->_CANCEL_CALLBACK_FUNCTION = callback;
}
void BUTTONS::CANCEL() {
    if (this->_CANCEL_CALLBACK_FUNCTION != nullptr) {
        // Call the function provided by the sketch
        this->_CANCEL_CALLBACK_FUNCTION();
    }
}


void BUTTONS::RESET()
{
    this->COUNTER = 0;
    this->ACTIVE = false;
    this->PUSHED = false;
}


bool BUTTONS::CHECK_IF_HELD_DOWN()
{
  
  
  int buttonCurrentState = digitalReadFast(this->PIN);

  // NO NEED TO GO FARTHER IF BUTTON IF NOT PRESSED
  if(buttonCurrentState == HIGH)
  {
    this->waitRelease = false;   // UPD-079: released, so the next CHECK_IF_PUSHED() press can count
    this->RESET();
    return false;
  }


  if (buttonCurrentState == LOW)
  {

    int butDelay=(this->DELAY * 500);  // divide by xxx is a guess cause (maybe clock speed of cpu)
    
    this->COUNTER += 1;
    if (this->COUNTER >= abs(butDelay)) {
        //this->COUNTER = 0;
        this->TIMES_PUSHED = 0;
        this->PUSHED = true;
        this->ACTIVE = true;
        return true;
    }
    
    //this->RESET();

    return false;
  }
  return false;
}

bool BUTTONS::CHECK_ON()
{
  int buttonCurrentState = digitalReadFast(this->PIN);
  if (buttonCurrentState == LOW)
  {
    return false;
  }
  return true;
}


void BUTTONS::SET_DELAY(int delay)
{
  this->DELAY = delay;
}


bool BUTTONS::CHECK_IF_PUSHED()
{

  if(this->BLINK_PIN != 0)
  {
    this->BLINK_CHECK();
  }

  //Serial.println(this->DELAY);

  int buttonCurrentState = digitalReadFast(this->PIN);
  
  if(this->_CANCEL_CALLBACK_FUNCTION != nullptr)
  {
    // UPD-080: count presses, not pin changes. A press counts once the pin has been LOW for
    // CANCEL_DEBOUNCE_MS without a change, and the next one only after it has been HIGH that long, so
    // contact bounce or a glitch on the wire can't add presses (F-042). TIMES_PUSHED = presses counted.
    uint32_t cancelTimerCurrent = millis();
    if (buttonCurrentState != this->buttonLastState)
    {
      this->buttonLastState = buttonCurrentState;
      this->cancelRawSinceMs = cancelTimerCurrent;   // the pin changed: start timing the new level
    }
    bool steady = (cancelTimerCurrent - this->cancelRawSinceMs) >= CANCEL_DEBOUNCE_MS;
    if (steady && buttonCurrentState == LOW && !this->cancelPressCounted)
    {
      this->cancelPressCounted = true;
      if (this->TIMES_PUSHED == 0)
      {
        this->cancelTimeTest_Last = cancelTimerCurrent;   // UPD-080: the window starts at the first press
      }
      this->TIMES_PUSHED += 1;
    }
    if (steady && buttonCurrentState == HIGH)
    {
      this->cancelPressCounted = false;
    }


    // WANT THE (CANCEL) 3 TIME BUTTON PRESS TO BE QUICK
    // CLEAR TIMES PUSHED AFTER xx AMOUINT OF TIME...
    // EXAMPLE: TWO QUICK PRESSES BUT NO THIRD, CLEAR THE TWO AFTER xx AMOUNT OF TIME

    // UPD-080: 3500 ms from the first press (it was a fixed 3.5 s clock that ran on its own).
    if (this->TIMES_PUSHED > 0 && (cancelTimerCurrent - this->cancelTimeTest_Last) >= 3500) // 1000 = 1 second
    {
      /* tone(this->BUZZER_PIN, 1500, 250);
      delay(250); */
      this->TIMES_PUSHED = 0;
    }

    // ONLY CALL THE CALL BACK IF THE FUNCTION HAS BEEN SET AND BUTTON IS ACTIVE
    if(this->ACTIVE)
    {

      if(this->TIMES_PUSHED >= 3) // UPD-080: 3 presses (was more than 5 pin changes)
      {
        // UPD-090 (F-037): no beep here, so the cancel callback runs at once and the stop reaches the Nano
        // first. The sketch's cancel plays the cycle-off tune.
        this->TIMES_PUSHED = 0;
        this->COUNTER = 0;
        this->PUSHED = false;
        //this->ACTIVE = false;
        this->CANCEL();
        return false;
      }

    }
  }

  // Serial.println(buttonCurrentState);


  // NO NEED TO GO FARTHER IF BUTTON IF NOT PRESSED
  if(buttonCurrentState == HIGH)
  {
    this->COUNTER = 0;
    this->PUSHED = false;
    this->waitRelease = false;   // UPD-079: released, so the next press can count
    return false;
  }


  if(this->ACTIVE)
  {
    this->PUSHED = false;
    return false;
  }

  // UPD-079: this press already counted; nothing more until the button is released.
  if(this->waitRelease)
  {
    this->PUSHED = false;
    return false;
  }

  // KEEP THIS AT THE END OF FUNCTION...
  // CHECK BUTTON PUSHED FOR xx AMOUNT OF TIME
  int butDelay=(this->DELAY * 500);  // divide by xxx is a guess cause (maybe clock speed of cpu)
  
  this->COUNTER += 1;
  if (this->COUNTER >= abs(butDelay)) {
      //this->COUNTER = 0;
      this->TIMES_PUSHED = 0;
      this->cancelPressCounted = true;   // UPD-080: the press that started it is not a cancel press
      this->PUSHED = true;
      this->ACTIVE = true;
      this->waitRelease = true;   // UPD-079
      return true;
  }

  return false;
}



void BUTTONS::BLINK_CHECK()
{
    if(this->BLINK && this->BLINK_PIN != 0)
    {
      unsigned long currentMillis = millis();
      if ((currentMillis - this->blinkPreviousMillis) >= this->blinkInterval) {
        this->blinkPreviousMillis = currentMillis; // Save last time
        this->blinkPinState = (this->blinkPinState == LOW) ? HIGH : LOW; // Toggle
        digitalWrite(this->BLINK_PIN, this->blinkPinState);
      }
    }
}

void BUTTONS::BLINK_TURN_OFF()
{

  this->BLINK = false;

  if(this->BLINK_PIN != 0)
  {
    digitalWrite(this->BLINK_PIN, LOW);
  }

}