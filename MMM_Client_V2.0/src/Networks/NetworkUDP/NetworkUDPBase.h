#pragma once

#ifdef CFG_MMM_NETWORK_UDP

#include "Networks/INetwork.h"
#include <Udp.h>

class NetworkUDPBase : public INetwork {
public:
    void begin() final;
    void sendMessage(const MidiMessage& message) final;
    void sendString(const String&) final {}
    std::optional<MidiMessage> readMessage() final;

protected:
    virtual UDP& socket() = 0;
    virtual void beginInterface() = 0;
    // Service the interface and return 0.0.0.0 until it is ready to bind.
    virtual IPAddress pollInterface() = 0;

private:
    IPAddress m_boundAddress;
    IPAddress m_peerAddress;
    uint16_t m_peerPort = 0;
    unsigned long m_lastBindAttempt = 0;
    bool m_bound = false;
    bool serviceConnection(UDP& udp);
};

#endif
