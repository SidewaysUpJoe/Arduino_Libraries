// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// structs.h, part of ROATARY_TABLE_UI_TALK (version in library.properties).
// structs.h v4.0.0  2026-11-27
// Shared by the Giga M7, the Nano ESP32 and the CrowPanel: all three must be built
// with the same copy, because the packed structs are sent byte for byte.
// History:
//   2.0.0  2026-11-26  CONTROLLER_SETTINGS.TableRatio int8_t -> uint16_t (ratios over 127);
//          new commands MOVE_TO_LAP and MOVE_TO_ANGLE (absolute move, added at the end so
//          the older command numbers keep their values). UPD-011, UPD-012. Claude (Opus 5.5).
//   2.1.0  2026-11-26  cmdNamesEnum is made from one list, CMD_NAMES_LIST, which also gives
//          getCMD_Name() every name; command numbers unchanged (UPD-036, F-030). Claude (Opus 5.5).
//   2.2.0  2026-11-26  New command OSCILLATE (66, added at the end, so older numbers stay the same) and
//          OSCILLATE_MODE for the Milling Arc oscillation (UPD-027). Claude (Opus 5.5).
//   2.2.0  2026-11-26  Comments for MOVE_TO_LAP and MOVE_TO_ANGLE match the code; no code change
//          (UPD-023). Claude (Opus 5.5).
//   2.3.0  2026-11-26  One packet per move (UPD-048, D-036, D-037): new command MOVE (67, added at the
//          end, so older numbers stay the same), the CMD_MOVE packet (kind of move, value, direction)
//          and its message type MOVE_PACKET (5), and MOVE_PACKET_KIND. directionCW, useAcceleration and
//          rapidMode stay in the list, unused, so the numbers don't shift (D-036). Claude (Opus 5.5).
//   3.0.0  2026-11-27  Safer link (UPD-016, UPD-050): new command LINK_VERSION (68, added at the end) and
//          LINK_PROTOCOL_VERSION. The packet frame changed (see My_ROATARY_TABLE_UI_TALK.cpp), so a board
//          with 2.x can't talk to one with 3.0.0: build all three link boards together. Claude (Opus 5.5).
//   4.0.0  2026-11-27  Confirm and resend (UPD-068, UPD-057): new message type ACK_PACKET (6), the
//          CONFIRM_FLAG bit on the type byte, new command ACK (69, added at the end) and the CMD_ACK packet;
//          LINK_PROTOCOL_VERSION 4, because a 3.0.0 board drops a frame with CONFIRM_FLAG set: build all
//          three link boards with 4.0.0 together. Claude (Opus 5.5).
//
#ifndef SHARDED_WITH_LIB_H
#define SHARDED_WITH_LIB_H

enum MessageType: uint8_t {
  ALL = 1,
  SINGLE_FLOAT = 2,
  SEND_TXT = 3,
  BS = 4,
  MOVE_PACKET = 5,  // CMD_MOVE (UPD-048)
  ACK_PACKET = 6    // CMD_ACK (UPD-068): "your packet with this sequence number and CRC arrived"
};

// UPD-068: set on the type byte of a frame whose sender wants an ACK (type | CONFIRM_FLAG). Types are
// 1 to 6, so the bit is otherwise always 0, and 0x81 to 0x86 never equal the 0x7E and 0x7F flags.
// An ACK_PACKET never carries it (an ACK is never acknowledged).
const uint8_t CONFIRM_FLAG = 0x80;

// Every command, in wire order. The enum values and getCMD_Name() are both made from this
// one list, so they can't drift apart (F-030). Add new commands only at the end, so the
// older command numbers keep their values (all boards must use the same list).
#define CMD_NAMES_LIST(CMD) \
    CMD(NONE) \
    CMD(CYCLE_START_OPTION_CHANGED) \
    CMD(CYCLE_START_ON) \
    CMD(CYCLE_START_OFF) \
    CMD(CYCLE_START_TOGGLE) \
    CMD(SETTINGS_CONTROLLER) \
    CMD(SETTINGS_BHC) \
    CMD(SETTINGS_MILLING_ARCH) \
    CMD(SETTINGS_GEAR_CUTTING) \
    CMD(DISPLAY_DEGREES) \
    CMD(DISPLAY_FEED_RATE) \
    CMD(DISPLAY_RAPID) \
    CMD(DISPLAY_INCREMENT_SWITCH) \
    CMD(DISPLAY_INFO) \
    CMD(SET_FEED_RATE) \
    CMD(SET_ZERO) \
    CMD(SINGLE_FLOAT) \
    CMD(SEND_MAIN_SCREEN_INFO_BOTTOM_TEXT) \
    CMD(RESTART_ARDUINO) \
    CMD(RESTART_CROWPANEL) \
    CMD(GET_DISPLAY_INFO_FOR_CROW) \
    CMD(UI_DISPLAY_INIT) \
    CMD(SET_DISPLAY_INFO_IN_CROW) \
    CMD(ERROR_TEXT_MSG) \
    CMD(SET_ALL_CYCLE_OFF) \
    CMD(ALL_SETTINGS) \
    CMD(CYCLE_START_NO_SELECTION) \
    CMD(HANDWHEEL_INC) \
    CMD(NANO_SEND_GIGA_DEGREES) \
    CMD(GIGA_SEND_NANO_HW) \
    CMD(NANO_BOOTED_UP) \
    CMD(GIGA_SEND_NANO_FEED) \
    CMD(setZero) \
    CMD(setTableRatio) \
    CMD(setDriverMicroSteps) \
    CMD(setAccelerationMultiplier) \
    CMD(setFeedRateMultiplier) \
    CMD(setMaxSpeed) \
    CMD(MaxSpeed) \
    CMD(setRapidRate) \
    CMD(MOVE_CW) \
    CMD(MOVE_CCW) \
    CMD(FEED_BACK_AND_FORTH) \
    CMD(CANCEL_MOVMENT) \
    CMD(cMOVE) \
    CMD(running) \
    CMD(CONTINUOSLY_FULL_MOVE) \
    CMD(rapidMode) \
    CMD(directionCW) \
    CMD(useAcceleration) \
    CMD(stop) \
    CMD(MOVE_DEGREE) \
    CMD(BackLashSteps) \
    CMD(feed_rate) \
    CMD(setFeedRate) \
    CMD(updateUI) \
    CMD(currentDegrees) \
    CMD(error) \
    CMD(DriverMicroSteps) \
    CMD(TableRatio) \
    CMD(AccelerationMultiplier) \
    CMD(FeedRateMultiplier) \
    CMD(FEED_BACK_AND_FORTH_DEGREES_BETWEEN) \
    CMD(MOVE_STEPPER_MOTOR) \
    CMD(MOVE_TO_LAP)                           /* absolute move, part 1: val = whole turns from zero; the Controller no longer sends it (kept for grblHAL) */ \
    CMD(MOVE_TO_ANGLE)                         /* absolute move, part 2: val = degrees 0 to <360 within that turn; bol = true is CW; starts the move */ \
    CMD(OSCILLATE)                             /* Milling Arc oscillation (UPD-027): bol = true starts at val degrees; bol = false: val = an OSCILLATE_MODE */ \
    CMD(MOVE)                                  /* one packet per move (UPD-048): sent as a CMD_MOVE, never as a single packet */ \
    CMD(LINK_VERSION)                          /* link version check (UPD-050): bol = true asks for it; bol = false answers or announces, val = LINK_PROTOCOL_VERSION */ \
    CMD(ACK)                                   /* confirm and resend (UPD-068): sent only as a CMD_ACK, by the library itself */ \

// Version of the packet frame and command list (UPD-050). Boards that report a different number, or none,
// can't be trusted to read each other's packets; the Giga then blocks moves (D-039). Raise it whenever the
// frame or the meaning of a command changes. 3 = the frame with a sequence number and CRC-16 (UPD-016).
// 4 = 3 plus CONFIRM_FLAG and ACK_PACKET (UPD-068).
const uint8_t LINK_PROTOCOL_VERSION = 4;

enum class cmdNamesEnum: uint8_t
{
#define CMD_ENUM_ITEM(name) name,
    CMD_NAMES_LIST(CMD_ENUM_ITEM)
#undef CMD_ENUM_ITEM
};

// What an OSCILLATE packet with bol = false asks for; the number travels in val (UPD-027).
// "Higher degrees" is the direction in which the degrees the Nano reports go up (CCW in this code).
enum OSCILLATE_MODE : uint8_t {
  OSC_STOP = 0,           // end the oscillation with a controlled stop
  OSC_TOWARD_LOWER = 1,   // turn toward the slot start (lower degrees); nothing if already going that way
  OSC_TOWARD_HIGHER = 2   // turn toward the slot end (higher degrees); nothing if already going that way
};

// Kind of move in a CMD_MOVE packet (UPD-048, D-037). It sets the speed and ramp on the motor board.
// What val holds for each kind:
//   MOVE_KIND_INDEX       Index press: angle to go to, table degrees 0 to <360; rapid speed, full ramp
//   MOVE_KIND_HANDWHEEL   handwheel click: angle to go to, 0 to <360; feed speed, short ramp
//   MOVE_KIND_FEED_STEP   held Feed button and the boot nudge: degrees to turn (more than 0); feed speed, short ramp
//   MOVE_KIND_CONTINUOUS  continuous feed until a stop: val not used (0)
//   MOVE_KIND_SWING       Milling Arc oscillation start: slot start, 0 to <360 (span from
//                         FEED_BACK_AND_FORTH_DEGREES_BETWEEN, sent before); dirCW not used
// 0 is not a kind, so a packet left at its defaults moves nothing.
enum MOVE_PACKET_KIND : uint8_t {
  MOVE_KIND_INDEX = 1,
  MOVE_KIND_HANDWHEEL = 2,
  MOVE_KIND_FEED_STEP = 3,
  MOVE_KIND_CONTINUOUS = 4,
  MOVE_KIND_SWING = 5
};

struct __attribute__((packed)) CYCLE_START_ENABLED
{
  cmdNamesEnum cmd = cmdNamesEnum::CYCLE_START_OPTION_CHANGED;
  bool BHC = false;
  bool MillingArc = false;
  bool GearCutting = false;
  bool CutPie = false;
};

struct __attribute__((packed))CONTROLLER_SETTINGS
{
  cmdNamesEnum cmd = cmdNamesEnum::SETTINGS_CONTROLLER;
  float FeedRateMultiplier = 0.5f;
  uint16_t TableRatio = 0; // KEEP 0 AS DEFAULT, THERE IS A MEMORY CHECK TO SEE WHAT WAS SAVED AND IF NOTHING SAVE A SAFT ERROR WILL HAPPEN
  float AccelerationMultiplier = 1.062f;
  long BackLashSteps = 0;
  float MaxSpeed = 5000.0f;
  int DriverMicroSteps = 6400;
};

struct __attribute__((packed)) BHC_SETTINGS
{
  cmdNamesEnum cmd = cmdNamesEnum::SETTINGS_BHC;
  int16_t numOfHoles = 0;
  float offSet = 0.0;
};

struct __attribute__((packed)) MILLING_ARC_SETTINGS
{
  cmdNamesEnum cmd = cmdNamesEnum::SETTINGS_MILLING_ARCH;
  int16_t numSlots = 0;
  float offSet = 0.0;
  float degreesBetweenArc = 0.0;
};

struct __attribute__((packed)) GEAR_CUTTING_SETTINGS
{
  cmdNamesEnum cmd = cmdNamesEnum::SETTINGS_GEAR_CUTTING;
  int16_t numTeeth = 0;
};

struct __attribute__((packed)) DISPLAY_INFO
{
  cmdNamesEnum cmd = cmdNamesEnum::DISPLAY_INFO;
  float ui_lbMainCurrentCurrentDegrees = 0.0f;
  float ui_lbMainCurrentIndexingSelector = 0.0f;
  int8_t ui_lbMainCurrentRapid = 0;
  float ui_lbMainCurrentFeedRate = 0.0;
  float ui_lbMainCurrentHandWheelIncrements = 0.0f;
};




/*     SEND AND RECEIVE STRUCTS     

    IF MORE ADDED, NEED TO CHANGE SIZE IN .h
    uint8_t _buffer[175]; 

*/
struct __attribute__((packed)) CMD_PASSED_SINGLE_FLOAT
{
  cmdNamesEnum cmd = cmdNamesEnum::NONE;
  float val = 0.0;
  bool bol = false;
};

struct __attribute__((packed)) CMD_BOOL
{
  cmdNamesEnum cmd = cmdNamesEnum::NONE;
  bool val = false;
};

// One packet per move (UPD-048): the kind of move, its value and its direction together, so a move
// no longer depends on directionCW, useAcceleration and rapidMode packets sent before it.
// dirCW = true turns the same way as MOVE_CW (the degrees the Nano reports go down).
// 7 bytes on the PC host test. [A] bool is 1 byte on all three boards' compilers too, as
// CMD_PASSED_SINGLE_FLOAT already assumes; check sizeof(CMD_MOVE) on a board.
struct __attribute__((packed)) CMD_MOVE
{
  cmdNamesEnum cmd = cmdNamesEnum::MOVE;
  uint8_t kind = 0;      // a MOVE_PACKET_KIND
  float val = 0.0f;      // see MOVE_PACKET_KIND
  bool dirCW = false;
};

// UPD-068: the answer to a frame sent with CONFIRM_FLAG. seq and crc are that frame's sequence number and
// CRC, so the sender can tell which packet arrived. 4 bytes (all fixed-size types).
struct __attribute__((packed)) CMD_ACK
{
  cmdNamesEnum cmd = cmdNamesEnum::ACK;
  uint8_t seq = 0;
  uint16_t crc = 0;
};

struct __attribute__((packed)) CMD_SEND_CMD_ONLY
{
  cmdNamesEnum cmd = cmdNamesEnum::NONE;
};


struct __attribute__((packed)) CMD_SEND_CHAR
{
  cmdNamesEnum cmd = cmdNamesEnum::NONE;
  char txt[150] = "";
};


struct __attribute__((packed)) CMD_PASSED_FULL
{
  enum cmdNamesEnum cmd = cmdNamesEnum::NONE;
  DISPLAY_INFO displayInfo = DISPLAY_INFO();
  CYCLE_START_ENABLED cycleStartSet = CYCLE_START_ENABLED();
  CONTROLLER_SETTINGS controller_settings = CONTROLLER_SETTINGS();
  BHC_SETTINGS bhc_settings = BHC_SETTINGS();
  MILLING_ARC_SETTINGS millingArch_settings = MILLING_ARC_SETTINGS();
  GEAR_CUTTING_SETTINGS gearCutting_settings = GEAR_CUTTING_SETTINGS();
} ; // incomingDataStruct, currentSettingsStruct 


#endif