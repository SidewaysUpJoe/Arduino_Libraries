#pragma once

#include <Arduino.h> // Includes necessary Arduino core functions

typedef void (*CANCEL_CALLBACK)(); // A function pointer type that takes no arguments and returns void


class My-New_Test {
  public:
    // Constructor (called when an object is created)
    My-New_Test();
    void attach_CANCEL_CALLBACK(CANCEL_CALLBACK callback);

    private:
      void CANCEL();
      CANCEL_CALLBACK _CANCEL_CALLBACK_FUNCTION;

};
