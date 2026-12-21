#include "NetworkSerial.h"

#ifdef CFG_MMM_NETWORK_SERIAL

void NetworkSerial::begin() {
    Serial.begin(CFG_MMM_NETWORK_SERIAL_BAUD);
}

std::optional<MidiMessage> NetworkSerial::readMessage() {
    return m_parser.read(Serial);
}

void NetworkSerial::sendMessage(const MidiMessage& message) {
    Serial.write(message.buffer.data(), message.length);
}

void NetworkSerial::sendString(const String& msg) {
    Serial.println(msg);
}

#endif
