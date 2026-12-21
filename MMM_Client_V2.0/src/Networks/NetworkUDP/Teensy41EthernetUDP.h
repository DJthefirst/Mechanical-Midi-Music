#pragma once

#if defined(CFG_MMM_NETWORK_UDP) && defined(ARDUINO_TEENSY41)

#include "NetworkUDPBase.h"
#include <NativeEthernet.h>

class Teensy41EthernetUDP final : public NetworkUDPBase {
private:
    UDP& socket() override { return m_udp; }
    void beginInterface() override;
    IPAddress pollInterface() override;

    EthernetUDP m_udp;
};

#endif
