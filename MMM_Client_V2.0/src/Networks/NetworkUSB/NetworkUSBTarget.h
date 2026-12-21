#pragma once

#if defined(CFG_MMM_NETWORK_USB)
    #if defined(ARDUINO_TEENSY41)
        #define MMM_USB_MIDI_TEENSY41
    #elif defined(ARDUINO_ARCH_ESP32)
        #include <sdkconfig.h>
        #if defined(CONFIG_IDF_TARGET_ESP32S3)
            #define MMM_USB_MIDI_ESP32_S3
        #endif
    #endif
#endif
