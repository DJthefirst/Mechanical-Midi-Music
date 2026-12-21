#pragma once

#ifdef CFG_MMM_NETWORK_DIN

#include "INetwork.h"
#include "MidiStreamParser.h"

class NetworkDIN : public INetwork {
public:
    void begin() override;
    void sendMessage(const MidiMessage& message) override;
    void sendString(const String&) override {}
    std::optional<MidiMessage> readMessage() override;

private:
    MidiStreamParser m_parser;
};

#endif