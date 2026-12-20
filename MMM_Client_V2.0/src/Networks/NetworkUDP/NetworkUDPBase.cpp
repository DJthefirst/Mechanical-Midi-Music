#include "NetworkUDPBase.h"

#ifdef CFG_MMM_NETWORK_UDP

#include "Networks/MidiStreamParser.h"

#ifndef CFG_MMM_NETWORK_UDP_PORT
    #define CFG_MMM_NETWORK_UDP_PORT 5004
#endif
#ifndef CFG_MMM_NETWORK_UDP_ADDRESS
    #define CFG_MMM_NETWORK_UDP_ADDRESS {239,255,77,77}
#endif

namespace {
constexpr uint8_t groupOctets[] = CFG_MMM_NETWORK_UDP_ADDRESS;
static_assert(sizeof(groupOctets) == 4, "UDP MIDI multicast address must have four octets");
static_assert((groupOctets[0] >= 224 && groupOctets[0] <= 239) ||
              (groupOctets[0] == 0 && groupOctets[1] == 0 && groupOctets[2] == 0 && groupOctets[3] == 0),
              "UDP MIDI address must be multicast or 0.0.0.0 (unicast only)");
const IPAddress groupAddress(groupOctets);
static_assert(CFG_MMM_NETWORK_UDP_PORT > 0 && CFG_MMM_NETWORK_UDP_PORT <= 65535,
              "UDP MIDI port must be between 1 and 65535");
const IPAddress noAddress(0, 0, 0, 0);
constexpr unsigned long bindRetryMs = 1000;

}

void NetworkUDPBase::begin() {
    m_lastBindAttempt = millis() - bindRetryMs;
    beginInterface();
}

bool NetworkUDPBase::serviceConnection(UDP& udp) {
    const IPAddress address = pollInterface();
    const bool connected = address != noAddress;
    if (m_bound && (!connected || m_boundAddress != address)) {
        udp.stop();
        m_bound = false;
        m_peerPort = 0;
    }
    if (connected && !m_bound && millis() - m_lastBindAttempt >= bindRetryMs) {
        m_lastBindAttempt = millis();
        m_bound = groupAddress == noAddress
            ? udp.begin(CFG_MMM_NETWORK_UDP_PORT)
            : udp.beginMulticast(groupAddress, CFG_MMM_NETWORK_UDP_PORT);
        m_boundAddress = address;
    }
    return m_bound;
}

std::optional<MidiMessage> NetworkUDPBase::readMessage() {
    UDP& udp = socket();
    if (!serviceConnection(udp)) return std::nullopt;

    const int length = udp.parsePacket();
    if (length <= 0) return std::nullopt;
    if (length > MAX_PACKET_LENGTH) {
        udp.flush();
        return std::nullopt;
    }

    MidiMessage message;
    if (udp.read(message.buffer.data(), length) != length) {
        udp.flush();
        return std::nullopt;
    }
    message.length = static_cast<uint8_t>(length);
    if (!MidiStreamParser::isCompleteMessage(message)) return std::nullopt;

    m_peerAddress = udp.remoteIP();
    m_peerPort = udp.remotePort();
    return message;
}

void NetworkUDPBase::sendMessage(const MidiMessage& message) {
    if (!m_bound || m_peerPort == 0 || !MidiStreamParser::isCompleteMessage(message)) return;
    UDP& udp = socket();
    if (!udp.beginPacket(m_peerAddress, m_peerPort)) return;
    if (udp.write(message.buffer.data(), message.length) != message.length) {
        // Do not transmit a partial MIDI message; rebind on the next poll.
        udp.stop();
        m_bound = false;
        m_peerPort = 0;
        return;
    }
    udp.endPacket();
}

#endif
