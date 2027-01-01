// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_ROATARY_TABLE_UI_TALK.h (version in library.properties).
// My_ROATARY_TABLE_UI_TALK.h v4.0.0  2026-11-27
// History:
//   2.1.0  2026-11-26  Receive buffer size is a named constant, so sendStruct() can check at
//          compile time that every struct fits (UPD-036, F-030); settings_check.h added (UPD-035,
//          F-034). Claude (Opus 5.5).
//   2.2.1  2026-11-26  Receive re-syncs after a lost or damaged byte: expectedLength(), the time of the
//          last byte and PACKET_TIMEOUT_MS added (UPD-062, F-010, P-009). Claude (Opus 5.5).
//   2.3.0  2026-11-26  SEND_MOVE() and attach_PROCESS_MOVE_DATA() for the CMD_MOVE packet (UPD-048).
//          Claude (Opus 5.5).
//   3.0.0  2026-11-27  Safer link (UPD-016): sequence number and CRC-16 in every packet, repeated packets
//          dropped, frames in the old 2.x layout counted in oldFramesSeen (UPD-050). Claude (Opus 5.5).
//   4.0.0  2026-11-27  Confirm and resend (UPD-068, UPD-057, D-029, D-043): the SEND_ functions take
//          confirm = true to ask for an ACK; a queue of CONFIRM_QUEUE_SIZE packets, one in flight; resends
//          from RECEIVE_DATA_CHECK(); attach_LINK_FAILED(), setConfirmTiming(), the link counters and
//          linkDown. With confirm left false a packet is sent exactly as in 3.0.0. Claude (Opus 5.5).
//
#pragma once
#ifndef ROATARY_TABLE_UI_TALK_H
#define ROATARY_TABLE_UI_TALK_H

#include <Arduino.h>


#ifndef SHARDED_WITH_LIB_H
#include "structs.h"
#endif

#include "settings_check.h"   // CHECK_CONTROLLER_SETTINGS() for the UI and the Giga (F-034)

typedef void (*_PROCESS_SINGLE_DATA)(CMD_PASSED_SINGLE_FLOAT dataPassed); // A function pointer type that takes no arguments and returns void
typedef void (*_PROCESS_FULL_DATA)(CMD_PASSED_FULL dataPassed); // A function pointer type that takes no arguments and returns void
typedef void (*_PROCESS_SINGLE_TXT_DATA)(CMD_SEND_CHAR dataPassed); // A function pointer type that takes no arguments and returns void
typedef void (*_PROCESS_MOVE_DATA)(CMD_MOVE dataPassed);   // called for each CMD_MOVE received (UPD-048)
// UPD-068: called when a packet sent with confirm = true got no ACK after every resend, or didn't fit the
// queue. cmd is that packet's command (its first data byte). What to do (D-029) is up to the sketch.
typedef void (*_LINK_FAILED)(cmdNamesEnum cmd);

class ROATARY_TABLE_UI_TALK
{
  public:
    ROATARY_TABLE_UI_TALK(HardwareSerial& serial, uint32_t baud = 115200);
    HardwareSerial& _serial;
    void beginTalk(int8_t RX = 0, int8_t TX = 0);
    const char* getCMD_Name(cmdNamesEnum currentState);
    // UPD-068: confirm = true asks the other board for an ACK and resends until it comes (see
    // setConfirmTiming()). Returns false only when a confirmed packet didn't fit the queue (it is then
    // not sent, and the LINK_FAILED callback is called). With confirm = false the packet is sent at
    // once, exactly as in 3.0.0, and true is returned.
    bool SEND_DATA_PACKETS_SINGLE_FLOAT(CMD_PASSED_SINGLE_FLOAT dataPassed, bool confirm = false);
    bool SEND_DATA_PACKETS_FULL(CMD_PASSED_FULL dataPassed, bool confirm = false);
    bool SEND_DATA_TXT(CMD_SEND_CHAR dataPassed, bool confirm = false);
    bool SEND_TEXT(cmdNamesEnum cmd, const char* newText, bool confirm = false);
    bool SEND_MOVE(CMD_MOVE dataPassed, bool confirm = false);   // UPD-048
    // Reads what arrived and, since 4.0.0, also does the resends (UPD-068): call it every loop pass.
    void RECEIVE_DATA_CHECK();

    // ---- Confirm and resend (UPD-068) ----
    void attach_LINK_FAILED(_LINK_FAILED callback);
    // ackWaitMs: how long to wait for an ACK before each resend (D-043: 20 ms). resends: how many times a
    // packet is sent again before it counts as failed (D-029: 3). repeatWindowMs: for how long after a
    // confirmed packet arrived an identical one counts as its resend; after that it counts as new, so a
    // board that restarted and sends the same bytes again is not ignored. [A] 1000 ms: longer than
    // every resend of the other board (4 x 20 ms) and shorter than a board restart; check on the bench.
    void setConfirmTiming(uint16_t ackWaitMs, uint8_t resends, uint16_t repeatWindowMs = 1000);
    uint8_t pendingCount() const { return _qCount; }   // confirmed packets sent but not yet ACKed, plus queued
    static const uint8_t CONFIRM_QUEUE_SIZE = 4;        // [A] 4 waiting behind the one in flight (plan, D-043)
    bool linkDown = false;       // set when a packet failed after every resend; cleared by the next matching ACK (D-044)
    uint32_t acksReceived = 0;   // ACKs that matched the packet in flight
    uint32_t acksSent = 0;       // ACKs this end sent, resends of ACKs included
    uint32_t resendsSent = 0;
    uint32_t linkFailures = 0;   // packets dropped after every resend
    uint32_t queueOverflows = 0; // confirmed packets refused because the queue was full
    uint32_t staleAcks = 0;      // ACKs that matched nothing in flight
    void attach_PROCESS_SINGLE_DATA(_PROCESS_SINGLE_DATA callback);
    void attach_PROCESS_FULL_DATA(_PROCESS_FULL_DATA callback);
    void attach_PROCESS_SINGLE_TXT_DATA(_PROCESS_SINGLE_TXT_DATA callback);
    void attach_PROCESS_MOVE_DATA(_PROCESS_MOVE_DATA callback);   // UPD-048; with none attached, CMD_MOVE is ignored
    bool connected = false;

    // UPD-016: CRC-16/CCITT-FALSE (polynomial 0x1021, start 0xFFFF, no reflection, no final XOR) [M].
    // The host test checks it against that CRC's published check value for "123456789".
    static uint16_t crc16Update(uint16_t crc, uint8_t byte);
    static uint16_t crc16(const uint8_t* data, size_t len);

    // UPD-050: frames received in the old 2.x layout (start, type, length, data, XOR, end). A board that
    // sends them runs firmware older than this library. Counted, never processed.
    uint32_t oldFramesSeen = 0;
    // UPD-016: packets dropped because they repeated the last one exactly (same sequence number and CRC).
    uint32_t repeatsDropped = 0;

  private:
    // HardwareSerial& _serial;
    uint32_t _baud;
    char _START_FLAG = 0x7E;
    char _END_FLAG   = 0x7F;
    _PROCESS_SINGLE_DATA PROCESS_SINGLE_DATA_callback;
    _PROCESS_FULL_DATA PROCESS_FULL_DATA_callback;
    _PROCESS_SINGLE_TXT_DATA _PROCESS_SINGLE_TXT_DATA_callback;
    _PROCESS_MOVE_DATA PROCESS_MOVE_DATA_callback = nullptr;   // UPD-048
    void PROCESS_SINGLE_READ_DATA(CMD_PASSED_SINGLE_FLOAT dataPassed);
    void PROCESS_FULL_READ_DATA(CMD_PASSED_FULL dataPassed);
    void PROCESS_SINGLE_TXT_DATA(CMD_SEND_CHAR dataPassed);
   // void PROCESS_SINGLE_DATA(CMD_SEND_CMD_ONLY dataPassed);

  // UPD-016 frame: start, type, sequence number, length, data, CRC high byte, CRC low byte, end.
  enum ParseState {
    WAIT_START,
    READ_TYPE,
    READ_SEQ,
    READ_LENGTH,
    READ_DATA,
    READ_CRC_HI,
    READ_CRC_LO,
    WAIT_END
  };

  // UPD-050: a second, separate reader that only recognises the old 2.x frame, to count it.
  enum OldParseState {
    OLD_WAIT_START,
    OLD_READ_TYPE,
    OLD_READ_LENGTH,
    OLD_READ_DATA,
    OLD_READ_CHECKSUM,
    OLD_WAIT_END
  };


    // https://chatgpt.com/s/t_69d175a5f63c81919ea6d3a696de2b98
    template <typename T> void sendStruct(uint8_t type, const T &data);
    void oldFrameCheck(uint8_t byte);   // UPD-050
    void processMessage(uint8_t type, uint8_t* data, uint8_t len);
    int GetReceivedBufferSize();
    ParseState _state = WAIT_START;
    uint8_t _type;
    uint8_t _length;
    static const uint8_t RECEIVE_BUFFER_SIZE = 155;   // must hold the biggest struct sent; sendStruct() checks this at compile time
    uint8_t _buffer[RECEIVE_BUFFER_SIZE];
    uint8_t _index = 0;
    uint8_t _seq = 0;            // UPD-016: sequence number of the packet being read
    uint16_t _crc = 0xFFFF;      // UPD-016: CRC worked out over type, sequence number, length and data
    uint8_t _crcHi = 0;          // UPD-016: high byte of the CRC as received
    uint16_t _crcRx = 0;         // UPD-016: the CRC as received
    uint8_t _txSeq = 0;          // UPD-016: sequence number of the next packet sent; 255 wraps to 0
    bool _haveLast = false;      // UPD-016: a packet has been accepted, so _lastSeq and _lastCrc hold it
    uint8_t _lastSeq = 0;
    uint16_t _lastCrc = 0;
    OldParseState _oldState = OLD_WAIT_START;   // UPD-050
    uint8_t _oldType = 0;
    uint8_t _oldLength = 0;
    uint8_t _oldIndex = 0;
    uint8_t _oldXor = 0;
    // UPD-062: a part-received packet with no byte for this long, and nothing left to read, is dropped.
    // [A] 5 ms: a whole packet takes well under 1 ms at 2,000,000 baud; tune on the bench.
    static const unsigned long PACKET_TIMEOUT_MS = 5;
    unsigned long _lastByteMs = 0;   // millis() when the last byte was read
    uint8_t expectedLength(uint8_t type);   // UPD-062: the length a packet of that type must have, 0 if unknown
    // UPD-068: writes the frame for data into out (at least sizeof(T) + 7 bytes) and returns its length.
    template <typename T> uint8_t buildFrame(uint8_t type, const T &data, uint8_t* out);
    template <typename T> bool sendConfirmed(uint8_t type, const T &data);
    void sendAck(uint8_t seq, uint16_t crc);
    void confirmTick();                 // resend or give up the packet in flight
    void startNextInFlight();           // writes the next queued packet, if any
    void ackReceived(const CMD_ACK& ack);
    static const uint8_t MAX_FRAME = RECEIVE_BUFFER_SIZE + 7;
    uint8_t _qFrame[CONFIRM_QUEUE_SIZE + 1][MAX_FRAME];   // [0.._qCount) from _qHead, the first is in flight
    uint8_t _qLen[CONFIRM_QUEUE_SIZE + 1] = {0};
    uint8_t _qHead = 0;
    uint8_t _qCount = 0;
    uint8_t _inFlightTries = 0;         // times the packet in flight was written (1 = first send)
    unsigned long _inFlightMs = 0;      // millis() when it was last written
    uint16_t _ackWaitMs = 20;           // D-043
    uint8_t _resends = 3;               // D-029
    uint16_t _repeatWindowMs = 1000;    // [A] see setConfirmTiming()
    _LINK_FAILED LINK_FAILED_callback = nullptr;
    bool _confirmFlag = false;          // the packet being read asked for an ACK
    bool _haveLastConf = false;         // a confirmed packet was accepted: _lastConfSeq, _lastConfCrc, _lastConfMs hold it
    uint8_t _lastConfSeq = 0;
    uint16_t _lastConfCrc = 0;
    unsigned long _lastConfMs = 0;
    // END https://chatgpt.com/s/t_69d175a5f63c81919ea6d3a696de2b98

};

#endif // DATA_TRANSFER_PROCESSING_H
