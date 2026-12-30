#pragma once

#include "MidiMessage.h"

namespace SysExError {
    inline MidiMessage makeMessage(uint16_t source, uint16_t destination, uint8_t requestMsgId, uint16_t error) {
        const uint8_t payload[] = {requestMsgId, static_cast<uint8_t>(error >> 8), static_cast<uint8_t>(error)};
        return MidiMessage(source, destination, SysEx::Error, payload, sizeof(payload));
    }
}
