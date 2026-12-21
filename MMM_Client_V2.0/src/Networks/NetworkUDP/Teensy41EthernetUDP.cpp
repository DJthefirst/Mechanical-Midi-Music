#include "Teensy41EthernetUDP.h"

#if defined(CFG_MMM_NETWORK_UDP) && defined(ARDUINO_TEENSY41)

void Teensy41EthernetUDP::beginInterface() {
    const uint32_t high = HW_OCOTP_MAC1;
    const uint32_t low = HW_OCOTP_MAC0;
    uint8_t mac[] = {uint8_t(high >> 8), uint8_t(high), uint8_t(low >> 24),
                     uint8_t(low >> 16), uint8_t(low >> 8), uint8_t(low)};
    // NativeEthernet continues DHCP in the background.
    Ethernet.begin(mac, 0);
}

IPAddress Teensy41EthernetUDP::pollInterface() {
    return Ethernet.linkStatus() == LinkON ? Ethernet.localIP() : IPAddress(0, 0, 0, 0);
}

#endif
