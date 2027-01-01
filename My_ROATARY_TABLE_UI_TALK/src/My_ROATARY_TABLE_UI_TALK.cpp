// Fact tags: [V] verified (source named) | [M] from memory, NOT verified | [A] assumed, NOT verified
// Anything an AI wrote without [M] or [A] is a verified fact.
//
// My_ROATARY_TABLE_UI_TALK.cpp (version in library.properties).
// My_ROATARY_TABLE_UI_TALK.cpp v4.0.0  2026-11-27
// History:
//   2.1.0  2026-11-26  SEND_TEXT() copies at most the buffer size (snprintf, was strcpy);
//          sendStruct() builds the whole packet and writes it in one call, and refuses at compile
//          time a struct too big for the length byte or the receive buffer; getCMD_Name() is made
//          from CMD_NAMES_LIST, so it names every command (UPD-036, F-030). Claude (Opus 5.5).
//   2.2.1  2026-11-26  RECEIVE_DATA_CHECK() re-syncs after a lost or damaged byte (UPD-062, P-009): an
//          unknown type or a length that isn't that type's struct size is dropped at once (so the data
//          can no longer be written past _buffer, F-010), and a part-received packet is dropped after
//          PACKET_TIMEOUT_MS with nothing more to read. A start flag found there begins a new packet.
//          Packets sent are unchanged. Claude (Opus 5.5).
//   2.3.0  2026-11-26  CMD_MOVE packet, message type MOVE_PACKET (UPD-048): SEND_MOVE() sends it,
//          RECEIVE_DATA_CHECK() accepts it, and the attached PROCESS_MOVE_DATA callback gets it.
//          The other packets are unchanged. Claude (Opus 5.5).
//   3.0.0  2026-11-27  Safer link (UPD-016, F-014): every packet carries a sequence number and a CRC-16 in
//          place of the 1-byte XOR; the CRC covers type, sequence number, length and data. A packet that
//          repeats the last accepted one exactly is dropped. Frames in the old 2.x layout are counted in
//          oldFramesSeen, never processed (UPD-050). The length check and time-out of 2.2.1 stay.
//          Claude (Opus 5.5).
//   4.0.0  2026-11-27  Confirm and resend (UPD-068, UPD-057, D-029, D-043). A packet sent with confirm = true
//          has CONFIRM_FLAG on its type byte; the receiver answers it with an ACK (sequence number and CRC of
//          that frame) before processing it, and answers a resend of it again without processing it twice.
//          The sender keeps it, with up to CONFIRM_QUEUE_SIZE more waiting behind it, and RECEIVE_DATA_CHECK()
//          resends it every ackWaitMs until the ACK comes; after the last resend it is dropped with the rest
//          of the queue, linkDown is set and the LINK_FAILED callback is called. A packet sent with
//          confirm = false is the same bytes as in 3.0.0. Claude (Opus 5.5).
//
#include "My_ROATARY_TABLE_UI_TALK.h"


ROATARY_TABLE_UI_TALK::ROATARY_TABLE_UI_TALK(HardwareSerial& serial, uint32_t baud)
    : _serial(serial), _baud(baud)
{

}



void ROATARY_TABLE_UI_TALK::beginTalk(int8_t RX, int8_t TX)
{
    Serial.println("*[*]* TALK CONNECTION STARTING *[*]*");
    // different boards have different .begin() peramitors
    #if defined(ESP32)
        
        if(RX != 0 && TX != 0)
        {
            Serial.print("ESP32: WITH PINS "); Serial.print(RX); Serial.print(" "); Serial.println(TX);
            _serial.begin(_baud, SERIAL_8N1, RX, TX);
        }
        else
        {
            Serial.println("ESP32: NO PINS");
            _serial.begin(_baud, SERIAL_8N1);
        }
    #else
        _serial.begin(_baud, SERIAL_8N1);
        Serial.println("Not ESP32: NO PINS");
    #endif

    Serial.print("Baud Rate "); Serial.println(_baud);

    unsigned long startWait = millis();
    while (!_serial && (millis() - startWait < 2500)) {
        delay(10); 
    }

    if(!_serial)
    {
        this->connected = false;
        Serial.println("*[*]* TALK CONNECTION * NOT * ESTABLISHED *[*]*");
    }
    else
    {
        this->connected = true;
        Serial.println("*[*]* TALK CONNECTION ESTABLISHED *[*]*");
    }
}


void ROATARY_TABLE_UI_TALK::attach_PROCESS_SINGLE_DATA(_PROCESS_SINGLE_DATA callback)
{
    this->PROCESS_SINGLE_DATA_callback = callback;
}
void ROATARY_TABLE_UI_TALK::PROCESS_SINGLE_READ_DATA(CMD_PASSED_SINGLE_FLOAT dataPassed) {
    if (this->PROCESS_SINGLE_DATA_callback != nullptr) {
        this->PROCESS_SINGLE_DATA_callback(dataPassed);
    }
}



void ROATARY_TABLE_UI_TALK::attach_PROCESS_FULL_DATA(_PROCESS_FULL_DATA callback)
{
    this->PROCESS_FULL_DATA_callback = callback;
}
void ROATARY_TABLE_UI_TALK::PROCESS_FULL_READ_DATA(CMD_PASSED_FULL dataPassed) {
    if (this->PROCESS_FULL_DATA_callback != nullptr) {
        this->PROCESS_FULL_DATA_callback(dataPassed);
    }
}



void ROATARY_TABLE_UI_TALK::attach_PROCESS_SINGLE_TXT_DATA(_PROCESS_SINGLE_TXT_DATA callback)
{
    this->_PROCESS_SINGLE_TXT_DATA_callback = callback;
}
void ROATARY_TABLE_UI_TALK::PROCESS_SINGLE_TXT_DATA(CMD_SEND_CHAR dataPassed) {
    if (this->_PROCESS_SINGLE_TXT_DATA_callback != nullptr) {
        this->_PROCESS_SINGLE_TXT_DATA_callback(dataPassed);
    }
    else{
        Serial.print("\n ERROR IN PROCESS_SINGLE_TXT_DATA\n");
    }
}


void ROATARY_TABLE_UI_TALK::attach_PROCESS_MOVE_DATA(_PROCESS_MOVE_DATA callback)   // UPD-048
{
    this->PROCESS_MOVE_DATA_callback = callback;
}


bool ROATARY_TABLE_UI_TALK::SEND_MOVE(CMD_MOVE dataPassed, bool confirm)   // UPD-048
{
    dataPassed.cmd = cmdNamesEnum::MOVE;   // the receiver checks it
    if (confirm) return this->sendConfirmed(MOVE_PACKET, dataPassed);   // UPD-068
    this->sendStruct(MOVE_PACKET, dataPassed);
    return true;
}


bool ROATARY_TABLE_UI_TALK::SEND_DATA_PACKETS_FULL(CMD_PASSED_FULL dataPassed, bool confirm)
{
    if (confirm) return this->sendConfirmed(ALL, dataPassed);   // UPD-068
    this->sendStruct(ALL, dataPassed);
    return true;
}

bool ROATARY_TABLE_UI_TALK::SEND_DATA_PACKETS_SINGLE_FLOAT(CMD_PASSED_SINGLE_FLOAT dataPassed, bool confirm)
{
    //Serial.print("SEND SEND_DATA_PACKETS_SINGLE_FLOAT: "); Serial.print(dataPassed.val); Serial.print(" "); Serial.println(dataPassed.bol);
    if (confirm) return this->sendConfirmed(SINGLE_FLOAT, dataPassed);   // UPD-068
    this->sendStruct(SINGLE_FLOAT, dataPassed);
    return true;
}

bool ROATARY_TABLE_UI_TALK::SEND_DATA_TXT(CMD_SEND_CHAR dataPassed, bool confirm)
{
    //Serial.print("SEND TXT: ");
    //const char* nameIs = this->getCMD_Name(dataPassed.cmd);
    //Serial.println(nameIs);
    /* Serial.print("dataPassed.txt -> ");
    Serial.println(dataPassed.txt); */

    if (confirm) return this->sendConfirmed(SEND_TXT, dataPassed);   // UPD-068
    this->sendStruct(SEND_TXT, dataPassed);
    return true;
}

bool ROATARY_TABLE_UI_TALK::SEND_TEXT(cmdNamesEnum cmdPassed, const char* newText, bool confirm)
{

    CMD_SEND_CHAR dataSend;
    dataSend.cmd = cmdPassed;
    snprintf(dataSend.txt, sizeof(dataSend.txt), "%s", newText);   // cut to fit, always ends with 0 (F-030)

    if (confirm) return this->sendConfirmed(SEND_TXT, dataSend);   // UPD-068
    this->sendStruct(SEND_TXT, dataSend);
    return true;
}


// Length a packet of this type must have: the size of its struct, as sendStruct() sends it (UPD-062).
// Returns: that size, or 0 for a type this library never sends.
uint8_t ROATARY_TABLE_UI_TALK::expectedLength(uint8_t type)
{
    static_assert(sizeof(CMD_PASSED_FULL) <= RECEIVE_BUFFER_SIZE, "CMD_PASSED_FULL must fit _buffer");
    static_assert(sizeof(CMD_PASSED_SINGLE_FLOAT) <= RECEIVE_BUFFER_SIZE, "CMD_PASSED_SINGLE_FLOAT must fit _buffer");
    static_assert(sizeof(CMD_SEND_CHAR) <= RECEIVE_BUFFER_SIZE, "CMD_SEND_CHAR must fit _buffer");
    static_assert(sizeof(CMD_MOVE) <= RECEIVE_BUFFER_SIZE, "CMD_MOVE must fit _buffer");
    static_assert(sizeof(CMD_ACK) <= RECEIVE_BUFFER_SIZE, "CMD_ACK must fit _buffer");   // UPD-068
    switch (type) {
        case ALL:          return (uint8_t)sizeof(CMD_PASSED_FULL);
        case SINGLE_FLOAT: return (uint8_t)sizeof(CMD_PASSED_SINGLE_FLOAT);
        case SEND_TXT:     return (uint8_t)sizeof(CMD_SEND_CHAR);
        case MOVE_PACKET:  return (uint8_t)sizeof(CMD_MOVE);   // UPD-048
        case ACK_PACKET:   return (uint8_t)sizeof(CMD_ACK);    // UPD-068
        default:           return 0;
    }
}


void ROATARY_TABLE_UI_TALK::RECEIVE_DATA_CHECK()
{
    // UPD-062: a packet that stopped arriving part way (a byte lost on the line) is dropped once
    // nothing is left to read and no byte came for PACKET_TIMEOUT_MS, so the next packet is read
    // from its start instead of being swallowed as data.
    if (this->_state != WAIT_START && !_serial.available() &&
        (millis() - this->_lastByteMs) > PACKET_TIMEOUT_MS) {
        this->_state = WAIT_START;
    }

    while (_serial.available()) {

       // Serial.println("data incoming");

        uint8_t byte = _serial.read();
        this->_lastByteMs = millis();   // UPD-062
        this->oldFrameCheck(byte);      // UPD-050: counts old 2.x frames; changes nothing else

        switch (this->_state) {
            case WAIT_START:
                if (byte == this->_START_FLAG) this->_state = READ_TYPE;
                break;

            case READ_TYPE: {
                // UPD-068: the CONFIRM_FLAG bit asks for an ACK; the type is the other 7 bits.
                // An ACK that asks for an ACK is never sent, so it is treated as an unknown type.
                const bool confirm = (byte & CONFIRM_FLAG) != 0;
                const uint8_t type = (uint8_t)(byte & (uint8_t)~CONFIRM_FLAG);
                // UPD-062: an unknown type means a byte was lost; look for the next start flag.
                if (this->expectedLength(type) == 0 || (confirm && type == ACK_PACKET)) {
                    this->_state = (byte == this->_START_FLAG) ? READ_TYPE : WAIT_START;
                    break;
                }
                this->_type = type;
                this->_confirmFlag = confirm;
                this->_crc = crc16Update(0xFFFF, byte);   // UPD-016; the CRC covers the type byte as sent
                this->_state = READ_SEQ;
                break;
            }

            case READ_SEQ:   // UPD-016: any value 0 to 255
                this->_seq = byte;
                this->_crc = crc16Update(this->_crc, byte);
                this->_state = READ_LENGTH;
                break;

            case READ_LENGTH:
                // UPD-062, F-010: the length must be that type's struct size, which always fits _buffer.
                if (byte != this->expectedLength(this->_type)) {
                    this->_state = (byte == this->_START_FLAG) ? READ_TYPE : WAIT_START;
                    break;
                }
                this->_length = byte;
                this->_crc = crc16Update(this->_crc, byte);
                this->_index = 0;
                this->_state = READ_DATA;
                break;

            case READ_DATA:
                if (this->_index >= RECEIVE_BUFFER_SIZE) {   // guard only: the length check above keeps _index inside _buffer (F-010)
                    this->_state = WAIT_START;
                    break;
                }
                _buffer[this->_index++] = byte;
                this->_crc = crc16Update(this->_crc, byte);
                if (this->_index >= this->_length) this->_state = READ_CRC_HI;
                break;

            case READ_CRC_HI:
                this->_crcHi = byte;
                this->_state = READ_CRC_LO;
                break;

            case READ_CRC_LO:
                this->_crcRx = (uint16_t)(((uint16_t)this->_crcHi << 8) | byte);
                this->_state = WAIT_END;
                break;

            case WAIT_END:
                if (byte == this->_END_FLAG && this->_crcRx == this->_crc && this->_confirmFlag) {
                    // UPD-068: answer first, then process. A resend of the last confirmed packet (same
                    // sequence number and CRC, within the repeat window) is answered again but not
                    // processed twice; this is kept apart from the 3.0.0 repeat check below, so packets
                    // sent without confirm between a packet and its resend don't hide the resend.
                    this->sendAck(this->_seq, this->_crcRx);
                    const bool repeat = this->_haveLastConf && this->_seq == this->_lastConfSeq &&
                                        this->_crcRx == this->_lastConfCrc &&
                                        (millis() - this->_lastConfMs) <= this->_repeatWindowMs;
                    if (repeat) {
                        this->repeatsDropped++;
                    } else {
                        this->_haveLastConf = true;
                        this->_lastConfSeq = this->_seq;
                        this->_lastConfCrc = this->_crcRx;
                        this->_lastConfMs = millis();
                        this->processMessage(this->_type, _buffer, this->_length);
                    }
                } else if (byte == this->_END_FLAG && this->_crcRx == this->_crc) {
                    // UPD-016: the same sequence number and CRC as the last packet accepted is a repeat
                    // of it (a resend, UPD-057), not a new command.
                    if (this->_haveLast && this->_seq == this->_lastSeq && this->_crcRx == this->_lastCrc) {
                        this->repeatsDropped++;
                    } else {
                        this->_haveLast = true;
                        this->_lastSeq = this->_seq;
                        this->_lastCrc = this->_crcRx;
                        this->processMessage(this->_type, _buffer, this->_length);
                    }
                } else {
                    //Serial.println("Checksum error");
                }
                this->_state = WAIT_START;
                break;
            }
    }

    this->confirmTick();   // UPD-068: resend or give up the packet waiting for its ACK
}


// UPD-050: follows the byte stream as if it were in the old 2.x frame (start, type, length, data,
// XOR of the data, end) and counts each complete, correct old frame in oldFramesSeen. It never
// processes one. A 3.0.0 frame passes this check only if its sequence number equals the struct size,
// its XOR matches and its next byte is the end flag; that it is rare enough not to matter is [A].
void ROATARY_TABLE_UI_TALK::oldFrameCheck(uint8_t byte)
{
    switch (this->_oldState) {
        case OLD_WAIT_START:
            if (byte == (uint8_t)this->_START_FLAG) this->_oldState = OLD_READ_TYPE;
            break;

        case OLD_READ_TYPE:
            if (this->expectedLength(byte) == 0) {
                this->_oldState = (byte == (uint8_t)this->_START_FLAG) ? OLD_READ_TYPE : OLD_WAIT_START;
                break;
            }
            this->_oldType = byte;
            this->_oldState = OLD_READ_LENGTH;
            break;

        case OLD_READ_LENGTH:
            if (byte != this->expectedLength(this->_oldType)) {
                this->_oldState = (byte == (uint8_t)this->_START_FLAG) ? OLD_READ_TYPE : OLD_WAIT_START;
                break;
            }
            this->_oldLength = byte;
            this->_oldIndex = 0;
            this->_oldXor = 0;
            this->_oldState = OLD_READ_DATA;
            break;

        case OLD_READ_DATA:
            this->_oldXor ^= byte;
            this->_oldIndex++;
            if (this->_oldIndex >= this->_oldLength) this->_oldState = OLD_READ_CHECKSUM;
            break;

        case OLD_READ_CHECKSUM:
            this->_oldState = (byte == this->_oldXor) ? OLD_WAIT_END : OLD_WAIT_START;
            break;

        case OLD_WAIT_END:
            if (byte == (uint8_t)this->_END_FLAG) this->oldFramesSeen++;
            this->_oldState = OLD_WAIT_START;
            break;
    }
}



void ROATARY_TABLE_UI_TALK::processMessage(uint8_t type, uint8_t* data, uint8_t len)
{
    /* Serial.print("processMessage() type : ");
    Serial.println(type); */

    if (type == ALL && len == sizeof(CMD_PASSED_FULL)) {
        CMD_PASSED_FULL fData;
        memcpy(&fData, data, sizeof(CMD_PASSED_FULL));
        PROCESS_FULL_READ_DATA(fData);
    }
    else if (type == SINGLE_FLOAT && len == sizeof(CMD_PASSED_SINGLE_FLOAT)) {
        CMD_PASSED_SINGLE_FLOAT sData;
        memcpy(&sData, data, sizeof(CMD_PASSED_SINGLE_FLOAT));
         /* Serial.print("processMessage() data.val : "); Serial.print(sData.val);
         Serial.print(" data.bol : "); Serial.println(sData.bol); */
        PROCESS_SINGLE_READ_DATA(sData);
    }
    else if (type == SEND_TXT && len == sizeof(CMD_SEND_CHAR)) {
        CMD_SEND_CHAR sData;
        memcpy(&sData, data, sizeof(CMD_SEND_CHAR));
        PROCESS_SINGLE_TXT_DATA(sData);
    }
    else if (type == MOVE_PACKET && len == sizeof(CMD_MOVE)) {   // UPD-048
        CMD_MOVE mData;
        memcpy(&mData, data, sizeof(CMD_MOVE));
        if (mData.cmd == cmdNamesEnum::MOVE && this->PROCESS_MOVE_DATA_callback != nullptr) {
            this->PROCESS_MOVE_DATA_callback(mData);
        }
    }
    else if (type == ACK_PACKET && len == sizeof(CMD_ACK)) {   // UPD-068
        CMD_ACK aData;
        memcpy(&aData, data, sizeof(CMD_ACK));
        if (aData.cmd == cmdNamesEnum::ACK) this->ackReceived(aData);
    }

}


// UPD-016: CRC-16/CCITT-FALSE, one byte at a time, bit by bit (no table, to save memory).
uint16_t ROATARY_TABLE_UI_TALK::crc16Update(uint16_t crc, uint8_t byte) {
  crc ^= (uint16_t)((uint16_t)byte << 8);
  for (uint8_t bit = 0; bit < 8; bit++) {
    if (crc & 0x8000) {
      crc = (uint16_t)((crc << 1) ^ 0x1021);
    } else {
      crc = (uint16_t)(crc << 1);
    }
  }
  return crc;
}

uint16_t ROATARY_TABLE_UI_TALK::crc16(const uint8_t* data, size_t len) {
  uint16_t crc = 0xFFFF;
  for (size_t i = 0; i < len; i++) {
    crc = crc16Update(crc, data[i]);
  }
  return crc;
}


template <typename T> uint8_t ROATARY_TABLE_UI_TALK::buildFrame(uint8_t type, const T &data, uint8_t* packet) {
  // The length goes in one byte, and the receiver copies the data into _buffer (F-030).
  static_assert(sizeof(T) <= 255, "struct too big for the one-byte length");
  static_assert(sizeof(T) <= RECEIVE_BUFFER_SIZE, "struct too big for the receive buffer");

  const uint8_t* ptr = (const uint8_t*)(const void*)&data;
  const uint8_t length = (uint8_t)sizeof(T);

  // UPD-016 frame: start flag, type, sequence number, length, data, CRC-16 (high byte first) over
  // type, sequence number, length and data, end flag. UPD-068: the type byte may carry CONFIRM_FLAG.
  packet[0] = (uint8_t)this->_START_FLAG;
  packet[1] = type;
  packet[2] = this->_txSeq++;   // wraps from 255 to 0
  packet[3] = length;
  memcpy(&packet[4], ptr, length);
  uint16_t crc = crc16(&packet[1], (size_t)length + 3);
  packet[4 + length] = (uint8_t)(crc >> 8);
  packet[5 + length] = (uint8_t)(crc & 0xFF);
  packet[6 + length] = (uint8_t)this->_END_FLAG;
  return (uint8_t)(length + 7);
}


template <typename T> void ROATARY_TABLE_UI_TALK::sendStruct(uint8_t type, const T &data) {
  /* Serial.print("sendStruct() type: ");
  Serial.println(type); */

  // Whole packet in one buffer, written with one call (F-030).
  uint8_t packet[sizeof(T) + 7];
  this->buildFrame(type, data, packet);
  _serial.write(packet, sizeof(packet));   // Print::write(const uint8_t*, size_t) [M]; check each core's Print.h

}


// ---- Confirm and resend (UPD-068) ---------------------------------------------------------------

void ROATARY_TABLE_UI_TALK::attach_LINK_FAILED(_LINK_FAILED callback)
{
    this->LINK_FAILED_callback = callback;
}


void ROATARY_TABLE_UI_TALK::setConfirmTiming(uint16_t ackWaitMs, uint8_t resends, uint16_t repeatWindowMs)
{
    this->_ackWaitMs = ackWaitMs;
    this->_resends = resends;
    this->_repeatWindowMs = repeatWindowMs;
}


// Queues a packet that needs an ACK; it is written at once if nothing else is waiting for one.
// Returns: false if the queue is full (the packet is dropped and LINK_FAILED is called), true otherwise.
template <typename T> bool ROATARY_TABLE_UI_TALK::sendConfirmed(uint8_t type, const T &data) {
  static_assert(sizeof(T) + 7 <= MAX_FRAME, "frame too big for the confirm queue");
  const uint8_t slots = (uint8_t)(CONFIRM_QUEUE_SIZE + 1);
  if (this->_qCount >= slots) {
    this->queueOverflows++;
    if (this->LINK_FAILED_callback != nullptr) {
      this->LINK_FAILED_callback((cmdNamesEnum)((const uint8_t*)(const void*)&data)[0]);   // cmd is every struct's first byte
    }
    return false;
  }
  const uint8_t slot = (uint8_t)((this->_qHead + this->_qCount) % slots);
  this->_qLen[slot] = this->buildFrame((uint8_t)(type | CONFIRM_FLAG), data, this->_qFrame[slot]);
  this->_qCount++;
  if (this->_qCount == 1) this->startNextInFlight();
  return true;
}


// Writes the packet at the head of the queue, as its first send.
void ROATARY_TABLE_UI_TALK::startNextInFlight()
{
    if (this->_qCount == 0) return;
    _serial.write(this->_qFrame[this->_qHead], this->_qLen[this->_qHead]);
    this->_inFlightTries = 1;
    this->_inFlightMs = millis();
}


// Called from RECEIVE_DATA_CHECK(): resends the packet in flight once ackWaitMs passed with no ACK; after
// the last resend's wait, drops it and everything queued behind it (those commands would run late, after
// the link error), sets linkDown and calls LINK_FAILED. The callback comes last, so it may send again.
void ROATARY_TABLE_UI_TALK::confirmTick()
{
    if (this->_qCount == 0) return;
    if ((millis() - this->_inFlightMs) < this->_ackWaitMs) return;
    if (this->_inFlightTries <= this->_resends) {
        _serial.write(this->_qFrame[this->_qHead], this->_qLen[this->_qHead]);   // the same bytes: same sequence number and CRC
        this->_inFlightTries++;
        this->resendsSent++;
        this->_inFlightMs = millis();
        return;
    }
    const cmdNamesEnum cmd = (cmdNamesEnum)this->_qFrame[this->_qHead][4];   // the first data byte
    this->_qCount = 0;
    this->_qHead = 0;
    this->linkFailures++;
    this->linkDown = true;
    if (this->LINK_FAILED_callback != nullptr) this->LINK_FAILED_callback(cmd);
}


// An ACK came: if it names the packet in flight (sequence number and CRC), that one is done and the next
// queued packet is written. Any other ACK (late, or for a dropped packet) is only counted.
void ROATARY_TABLE_UI_TALK::ackReceived(const CMD_ACK& ack)
{
    if (this->_qCount > 0) {
        const uint8_t* f = this->_qFrame[this->_qHead];
        const uint8_t len = this->_qLen[this->_qHead];
        const uint16_t crc = (uint16_t)(((uint16_t)f[len - 3] << 8) | f[len - 2]);
        if (ack.seq == f[2] && ack.crc == crc) {
            this->acksReceived++;
            this->linkDown = false;   // D-044: the next good ACK clears a link error
            this->_qHead = (uint8_t)((this->_qHead + 1) % (CONFIRM_QUEUE_SIZE + 1));
            this->_qCount--;
            this->startNextInFlight();
            return;
        }
    }
    this->staleAcks++;
}


// Answers a frame that had CONFIRM_FLAG: its sequence number and CRC, in an ACK sent without confirm.
void ROATARY_TABLE_UI_TALK::sendAck(uint8_t seq, uint16_t crc)
{
    CMD_ACK a = CMD_ACK();
    a.seq = seq;
    a.crc = crc;
    this->sendStruct(ACK_PACKET, a);
    this->acksSent++;
}



const char* ROATARY_TABLE_UI_TALK::getCMD_Name(cmdNamesEnum currentState)
{
  switch (currentState)
  {
#define CMD_NAME_CASE(name) case cmdNamesEnum::name: return #name;
    CMD_NAMES_LIST(CMD_NAME_CASE)   // every command, from structs.h (F-030)
#undef CMD_NAME_CASE

      default:
          /* Serial.print("currentState =");
          Serial.println(currentState); */
          return "UNKNOWN";
  }
}


