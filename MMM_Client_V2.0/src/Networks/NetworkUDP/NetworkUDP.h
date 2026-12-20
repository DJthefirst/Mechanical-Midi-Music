#pragma once

#ifdef CFG_MMM_NETWORK_UDP

#if defined(ARDUINO_ARCH_ESP32)
    #ifdef CFG_MMM_NETWORK_UDP_WIFI_PORTAL
        #include "ESP32WifiPortalUDP.h"
        using NetworkUDP = ESP32WifiPortalUDP;
    #else
        #include "ESP32WifiUDP.h"
        using NetworkUDP = ESP32WifiUDP;
    #endif
#elif defined(ARDUINO_TEENSY41)
    #ifdef CFG_MMM_NETWORK_UDP_WIFI_PORTAL
        #error "The UDP Wi-Fi portal is only available on ESP32"
    #endif
    #include "Teensy41EthernetUDP.h"
    using NetworkUDP = Teensy41EthernetUDP;
#else
    #error "UDP MIDI requires ESP32 Wi-Fi or Teensy 4.1 Ethernet"
#endif

#endif
