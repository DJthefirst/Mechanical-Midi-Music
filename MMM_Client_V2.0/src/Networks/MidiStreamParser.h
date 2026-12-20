/*
 * MidiStreamParser.h
 *
 * Reassembles raw MIDI bytes from Serial and DIN into complete messages.
 * Each port keeps its own partial message and running status between reads.
 * Also validates standalone MIDI messages, such as UDP datagrams, without
 * using stream state.
 */

#pragma once

#include "MsgHandling/MidiMessage.h"
#include <optional>

class MidiStreamParser {
public:
    template<typename Port>
    std::optional<MidiMessage> read(Port& port);

    static bool isCompleteMessage(const MidiMessage& message);

private:
    MidiMessage m_pendingMessage;
    uint8_t m_expectedLength = 0;
    uint8_t m_runningStatus = 0;

    void resetPendingMessage();
    static constexpr uint8_t messageLength(uint8_t status);
};

inline constexpr uint8_t MidiStreamParser::messageLength(uint8_t status) {
    if (status < 0x80) return 0;
    if (status < 0xF0) {
        const uint8_t type = status & 0xF0;
        return (type == Midi::ProgramChange || type == Midi::ChannelPressure) ? 2 : 3;
    }
    if (status >= 0xF8 || status == 0xF6) return 1;
    switch (status) {
        case 0xF1:
        case 0xF3: return 2;
        case 0xF2: return 3;
        default: return 0;
    }
}

inline bool MidiStreamParser::isCompleteMessage(const MidiMessage& message) {
    const auto length = message.length;
    if (length == 0 || length > message.buffer.size()) return false;

    const bool sysEx = message.buffer[0] == 0xF0;
    if (sysEx) {
        if (length < 2 || message.buffer[length - 1] != 0xF7) return false;
    } else if (length != messageLength(message.buffer[0])) {
        return false;
    }

    for (uint8_t i = 1; i < length - (sysEx ? 1 : 0); ++i) {
        if (message.buffer[i] & MSB_BITMASK) return false;
    }
    return true;
}

inline void MidiStreamParser::resetPendingMessage() {
    m_pendingMessage.length = 0;
    m_expectedLength = 0;
}

// Parse one complete MIDI message while retaining partial input between calls.
template<typename Port>
std::optional<MidiMessage> MidiStreamParser::read(Port& port) {
    while (port.available() > 0) {
        const int byte = port.read();
        if (byte < 0) break;
        const uint8_t value = static_cast<uint8_t>(byte);

        // Real-time messages may occur between bytes of another message.
        if (value >= 0xF8) {
            MidiMessage realtime;
            realtime.buffer[0] = value;
            realtime.length = 1;
            return realtime;
        }

        // A fresh status resynchronizes the stream if the SysEx terminator was lost.
        if (m_pendingMessage.length && m_pendingMessage.buffer[0] == 0xF0 &&
            (value < 0x80 || value == 0xF7)) {
            if (m_pendingMessage.length >= MAX_PACKET_LENGTH) {
                resetPendingMessage();
                continue;
            }

            m_pendingMessage.buffer[m_pendingMessage.length++] = value;
            if (value == 0xF7) {
                MidiMessage complete = m_pendingMessage;
                resetPendingMessage();
                return complete;
            }
            continue;
        }

        if ((value & MSB_BITMASK) != 0) {
            resetPendingMessage();
            if (value == 0xF0) {
                m_runningStatus = 0;
                m_pendingMessage.buffer[0] = value;
                m_pendingMessage.length = 1;
                continue;
            }

            m_runningStatus = value < 0xF0 ? value : 0;
            m_expectedLength = messageLength(value);
            if (m_expectedLength == 0) continue;
            m_pendingMessage.buffer[0] = value;
            m_pendingMessage.length = 1;
        } else {
            if (m_pendingMessage.length == 0) {
                if (m_runningStatus == 0) continue;
                m_pendingMessage.buffer[0] = m_runningStatus;
                m_pendingMessage.length = 1;
                m_expectedLength = messageLength(m_runningStatus);
            }

            m_pendingMessage.buffer[m_pendingMessage.length++] = value;
        }

        if (m_expectedLength != 0 && m_pendingMessage.length == m_expectedLength) {
            MidiMessage complete = m_pendingMessage;
            resetPendingMessage();
            return complete;
        }
    }

    return std::nullopt;
}
