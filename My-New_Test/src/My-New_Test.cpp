#include "My-New_Test.h"


/**
 * @brief IF 'attach_CANCEL_CALLBACK()' USED
 * 
 * THREE QUICK BUTTON PRESSES WILL CANCEL
 * @param pin Pin Number
 * @param delay Seconds: How long button needs to be pushed before its triggered
 * @param buzzer_pin Optional - Used during 'CANCEL_CALLBACK', if not just pass 0 as pin
 * @param blink_pin Optional
 */
My-New_Test::My-New_Test()
{
  
}


/**
 * @brief attach_CANCEL_CALLBACK()
 * 
 * FUNCTION TO CALL WHEN BUTTON GETS THREES QUICK PRESSES
 * 
 * 
 */
void My-New_Test::attach_CANCEL_CALLBACK(CANCEL_CALLBACK callback) {
    this->_CANCEL_CALLBACK_FUNCTION = callback;
}
void My-New_Test::CANCEL() {
    if (this->_CANCEL_CALLBACK_FUNCTION != nullptr) {
        // Call the function provided by the sketch
        this->_CANCEL_CALLBACK_FUNCTION();
    }
}



