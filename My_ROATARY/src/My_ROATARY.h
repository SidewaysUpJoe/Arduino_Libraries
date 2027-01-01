// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_ROATARY.h (version in library.properties). Pins and SharedData for all boards.
// My_ROATARY.h v2.0.2  2026-11-26
// SharedData sits at 0x38000000 and is read by both Giga cores, so the M7 sketch and the
// M4 sketch must be built with the same copy of this file.
// History:
//   2.0.0  2026-11-26  SharedData.TableRatio uint8_t -> uint16_t and DriverMicroSteps
//          int -> int32_t (UPD-012). The struct layout changed. Claude (Opus 5.5).
//   2.0.1  2026-11-26  Nano pins written as board pin names D7, D8, D2, D3 instead of
//          plain numbers, so they stay on the same physical pins with Arduino pin
//          numbers or GPIO numbers (UPD-021). With Arduino pin numbers the values are
//          the same as before. Claude (Opus 5.5).
//   2.0.2  2026-11-26  New error oscOutsideSlot (3) and its message, sent by Nano_Stepper when the
//          motor is found outside the slot during a Milling Arc oscillation (UPD-039). SharedData
//          is unchanged. Claude (Opus 5.5).
//
#pragma once
#ifndef MY_ROTARY_TABLE_H
#define MY_ROTARY_TABLE_H

#include <Arduino.h> // Includes necessary Arduino core functions


// ***********  CROW CONFIG
#define CROW_TO_GIGA_TALKING_SERIAL Serial1 // NEEDS TO BE AT TOP
#define CROW_TO_GIGA_TALKING_SERIAL_BAUD 2000000 // 3500000 2000000  115200
#define UART1_EXTRA_GPIO_TXD 47      // Define GPIO number 47 as UART1 TXD pin
#define UART1_EXTRA_GPIO_RXD 48      // Define GPIO number 48 as UART1 RXD pin

/* #define CROW_TO_NANO_TALKING_SERIAL Serial3 // NEEDS TO BE AT TOP
#define CROW_TO_NANO_TALKING_SERIAL_BAUD 115200 // 2000000  115200
#define UART_IN_EXTRA_GPIO_TXD 34      // white
#define UART_IN_EXTRA_GPIO_RXD 33      // yellow */




// ***********  NANO CONFIG
// DO NOT USE D6 (GPIO9)
// IT IS SET TO 'HIGH' FROM THE FastAccelStepperEngine() LIB

#define NANO_TO_GIGA_SERIAL Serial1 // NEEDS TO BE AT TOP
//#define NANO_TO_GIGA_SERIAL_BAUD 2000000 // use GIGA_TO_NANO_SERIAL_BAUD
// Board pin names (D2, D3, D7, D8), not plain numbers: they point to the same physical
// pins whether the build uses Arduino pin numbers or GPIO numbers
// [V] arduino-esp32 variants/arduino_nano_nora/pins_arduino.h.
#define NANO_TO_GIGA_PIN_RX D7  // yellow
#define NANO_TO_GIGA_PIN_TX D8  // gray


#define NANO_PIN_STEPPER_STEP D2  // green / solid yellow
#define NANO_PIN_STEPPER_DIR D3 // yellow / double yellow



/* #define NANO_TO_CROW_SERIAL Serial2 // NEEDS TO BE AT TOP
//#define NANO_TO_CROW_SERIAL_BAUD 115200 // use CROW_TO_NANO_TALKING_SERIAL_BAUD
#define NANO_TO_CROW_PIN_TX 4 // yellow
#define NANO_TO_CROW_PIN_RX 5 // white */

/* #define NANO_PIN_displayMini_SDA A4 // GREEN  & YELLOW
#define NANO_PIN_displayMini_SCL A5 // WHITE 

#define NANO_PIN_EncoderA 2 // WHITE
#define NANO_PIN_EncoderB 3 // GREEN  */






// ***************  GIGA CONFIG
#define GIGA_TO_CROW_TALKING_SERIAL Serial3 // NEEDS TO BE AT TOP
//#define GIGA_TO_CROW_TALKING_SERIAL_BAUD 2000000 // CROW_TO_GIGA_TALKING_SERIAL_BAUD
#define GIGA_TO_CROW_PIN_TX 16  //
#define GIGA_TO_CROW_PIN_RX 17 //

#define GIGA_TO_NANO_SERIAL Serial4 
#define GIGA_TO_NANO_SERIAL_BAUD 2000000 
#define GIGA_TO_NANO_PIN_TX 14  //
#define GIGA_TO_NANO_PIN_RX 15 //

#define gigaPin_degreeIndexRoatarySwitch A3
#define gigaPin_rapidSelector A4
#define gigaPin_FeedRate A5


// NEED IF CAUSE DIFFERENT ARDUINO BOARD READ THIS FILE AND NOT ALL HAVE AN A13 PIN
#if defined(ARDUINO_GIGA) 
  #define gigaPin_buzzard A13 // NEEDS TO BE A13 FOR DAC1 USE
#endif

#define gigaPin_stepper_STEP 2 // solid yellow
#define gigaPin_stepper_DIR 34 // double yellow

#define gigaPin_ram_HOLD 9 // 
#define gigaPin_ram_CS 10 // 
#define gigaPin_ram_MOSI 11 // 90 MOSI / COPI Pin
#define gigaPin_ram_MISO 12 // 89 MISO / CIPO Pin
#define gigaPin_ram_SCK 13 // 91 SCK Pin

#define gigaPin_cyclestart_button 25 // IN BOX - GRAY AND THEN YELLOW
#define gigaPin_cyclestart_blink 48 // IN BOX - PURPLE
#define gigaPin_zeroOut_button 24

#define gigaPin_index_button 27
#define gigaPin_index_direction_switch 28


#define gigaPin_EncoderA 29 // WHITE
#define gigaPin_EncoderB 30 // GREEN 

#define gigaPin_feedCW_button 46
#define gigaPin_feedCCW_button 45
#define gigaPin_feed_continue_switch 47

// #define gigaPin_handwheel_PIN_A 23 // WHITE
// #define gigaPin_handwheel_PIN_B 22 // YELLOW
#define gigaPin_handwheel_SWITCH 44 // GREEN
#define gigaPin_handwheel_INCREMENT_SWITCH A6 // BLUE


#define gigaPin_displayMini_SDA 20 // GREEN  & YELLOW
#define gigaPin_displayMini_SCL 21 // WHITE 


/*
const uint8_t _SCA = 20; // i2C Chip
const uint8_t _SCL = 21;// i2C Chip

const uint8_t _CLK = 54; // (labeled SCK)
const uint8_t _DIO = 55;
*/





 

class MY_ROTARTY_TABLE_ERRORS
{

  public:
    enum ErrorID: uint8_t {
      TableRatioErr = 1,
      microStepsErr = 2,
      oscOutsideSlot = 3   // Nano_Stepper ended the Milling Arc oscillation (UPD-039)
    };


    char msg[4][50] = {"KEEP: PLACE HOLDER - KEEP",
                            "SETTINGS: MISSING TABLE RATIO - SETTING TO 1", 
                            "ERROR: MSG 2",
                            "OSCILLATION ENDED: MOTOR OUTSIDE THE SLOT"
                            };

};


struct __attribute__((packed)) SharedData
{

    volatile bool setAccelerationMultiplier = false;
    volatile float AccelerationMultiplier = 1.125f;

    volatile bool setTableRatio = false;
    volatile uint16_t TableRatio = 60;

    volatile int32_t DriverMicroSteps = 7200;
    volatile bool setDriverMicroSteps = false;

    volatile bool setFeedRateMultiplier = false;
    volatile float FeedRateMultiplier = 0.437f;

    volatile bool cMOVE = false;
    volatile bool directionCW = true;

    volatile bool CONTINUOSLY_FULL_MOVE = false;
    volatile bool FEED_BACK_AND_FORTH = false;
    volatile bool CANCEL_MOVMENT = false;
    volatile double FEED_BACK_AND_FORTH_DEGREES_BETWEEN = 0.0;
    volatile double FEED_BACK_AND_FORTH_START_DEGREE = 0.0;

    volatile bool useAcceleration = false;
    volatile bool setFeedRate = true;
    volatile bool setRapidRate = true;
    
    volatile bool setBackLashSteps = false;
    volatile uint8_t BackLashSteps = 0;
    
    volatile bool setMaxSpeed = false;
    volatile uint32_t MaxSpeed = 20000;

    volatile float feed_rate = 500.0f; 
    volatile float rapidSpeed = 8000.0f;
    volatile double MOVE_DEGREE = 0.0;
    volatile bool MOVE_CCW = false;
    volatile bool MOVE_CW = false;
    volatile float currentDegrees = 0.0;
    volatile long currentStepperPos = 0;
    volatile bool setZero = false;
    volatile bool updateUI = false;
    volatile bool rapidMode = false;
    volatile bool running = false;
    volatile bool stop = false;
    volatile uint32_t error = 0;

    volatile bool set_M4_FEED = false;
    volatile float M4_FEED;

    volatile bool set_M4_HW = false;
    volatile float M4_HW;

    volatile bool set_M4_ZERO = false;
    volatile float M4_CurrentDegrees = 0.0;


    volatile uint32_t magic;
};
#define SHARED_DATA_ADDR  0x38000000
#define magicKey  0xDEADBEEF
//SharedData* shared = reinterpret_cast<SharedData*>(SHARED_DATA_ADDR);



#endif