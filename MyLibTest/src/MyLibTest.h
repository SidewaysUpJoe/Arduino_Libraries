#pragma once

#include <Arduino.h> // Includes necessary Arduino core functions

typedef void (*CANCEL_CALLBACK)(); // A function pointer type that takes no arguments and returns void


class MyLibTest {
  public:
    // Constructor (called when an object is created)
    MyLibTest();
    void attach_CANCEL_CALLBACK(CANCEL_CALLBACK callback);

    private:
      void CANCEL();
      CANCEL_CALLBACK _CANCEL_CALLBACK_FUNCTION;

};
