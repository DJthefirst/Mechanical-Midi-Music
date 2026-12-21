/*
 * NetworkUSB.h
 *
 * Platform dispatcher for USB MIDI network implementations.
 * Includes the correct platform-specific header and #defines NetworkUSB
 * to the concrete class, following the same pattern as the Instruments.
 */

#pragma once

#include "NetworkUSBTarget.h"

#if defined(MMM_USB_MIDI_TEENSY41)
    #include "Networks/NetworkUSB/Teensy41_NetworkUSB.h"
    #define NetworkUSB Teensy41_NetworkUSB
#elif defined(MMM_USB_MIDI_ESP32_S3)
    #include "Networks/NetworkUSB/ESP32_S3_NetworkUSB.h"
    #define NetworkUSB ESP32_S3_NetworkUSB
#endif