/*
 * NetworkSerial.h
 *
 * Network implementation that supports serial communication
 */

#pragma once

#ifdef CFG_MMM_NETWORK_SERIAL

#include "Arduino.h"
#include "INetwork.h"
#include "MidiStreamParser.h"

class NetworkSerial : public INetwork{
public:
    NetworkSerial() = default;
    void begin() override;
    void sendMessage(const MidiMessage& message) override;
    void sendString(const String& message) override;
    std::optional<MidiMessage> readMessage() override;

private:
    MidiStreamParser m_parser;
};

#endif /* CFG_MMM_NETWORK_SERIAL */