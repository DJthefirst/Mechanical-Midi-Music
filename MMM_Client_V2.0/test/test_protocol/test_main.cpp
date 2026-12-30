#include <unity.h>

#include "MsgHandling/MidiMessage.h"
#include "MsgHandling/SysExError.h"
#include "Networks/MidiStreamParser.h"
#include "Networks/NetworkUSB/ESP32_S3_USBMidiCodec.h"
#include "Utility/Crc8.h"

void setUp() {}
void tearDown() {}

void test_sysex_constructor_creates_complete_packet() {
    const uint8_t payload[] = {0x12, 0x34};
    MidiMessage message(0x0123, 0x0234, SysEx::DistributorConstruct, payload, sizeof(payload));

    TEST_ASSERT_TRUE(message.isCompleteSysEx());
    TEST_ASSERT_EQUAL_UINT8(sizeof(payload), message.sysExPayloadLength());
    TEST_ASSERT_EQUAL_UINT16(0x0123, message.SourceID());
    TEST_ASSERT_EQUAL_UINT16(0x0234, message.DestinationID());
    TEST_ASSERT_EQUAL_UINT8(0xF7, message.buffer[message.length - 1]);
}

void test_sysex_error_includes_request_message_id_before_error_code() {
    const auto message = SysExError::makeMessage(0x18, SysEx::Server, SysEx::GetAllDistributors,
        SysExError::UnsupportedCommand);
    const uint8_t expected[] = {0xF0, 0x7D, 0x00, 0x18, 0x7F, 0x7F, 0x0E, 0x32, 0x00, 0x01, 0xF7};

    TEST_ASSERT_EQUAL_UINT8(sizeof(expected), message.length);
    TEST_ASSERT_EQUAL_HEX8_ARRAY(expected, message.buffer.data(), sizeof(expected));
}

void test_incomplete_sysex_has_no_payload() {
    MidiMessage message;
    message.buffer[0] = 0xF0;
    message.buffer[1] = SysEx::ID;
    message.length = SYSEX_HeaderSize;

    TEST_ASSERT_FALSE(message.isCompleteSysEx());
    TEST_ASSERT_EQUAL_UINT8(0, message.sysExPayloadLength());
}

void test_sysex_payload_is_bounded_to_packet_capacity() {
    uint8_t payload[MAX_PACKET_LENGTH] = {};
    MidiMessage message(1, 2, SysEx::Message, payload, sizeof(payload));

    TEST_ASSERT_EQUAL_UINT16(MAX_PACKET_LENGTH, message.length);
    TEST_ASSERT_EQUAL_UINT8(MAX_PACKET_LENGTH - SYSEX_HeaderSize - 1, message.sysExPayloadLength());
    TEST_ASSERT_TRUE(message.isCompleteSysEx());
}

void test_crc_detects_record_corruption() {
    uint8_t record[] = {0x00, 0x7F, 0x12, 0x34, 0x56};
    const uint8_t checksum = Utility::crc8(record, sizeof(record));

    record[2] ^= 0x01;
    TEST_ASSERT_NOT_EQUAL(checksum, Utility::crc8(record, sizeof(record)));
}

void test_usb_midi_codec_round_trips_note_on() {
    MidiMessage message;
    message.buffer[0] = 0x92;
    message.buffer[1] = 60;
    message.buffer[2] = 100;
    message.length = 3;

    uint8_t offset = 0;
    const auto packet = ESP32_S3_USBMidiCodec::encodePacket(message, offset);
    TEST_ASSERT_EQUAL_UINT8(0x09, packet[0]);
    TEST_ASSERT_EQUAL_UINT8(0x92, packet[1]);
    TEST_ASSERT_EQUAL_UINT8(60, packet[2]);
    TEST_ASSERT_EQUAL_UINT8(100, packet[3]);
    TEST_ASSERT_EQUAL_UINT8(message.length, offset);

    ESP32_S3_USBMidiCodec codec;
    const auto result = codec.decodePacket(packet);
    TEST_ASSERT_TRUE(result.message.has_value());
    TEST_ASSERT_EQUAL_UINT8(message.length, result.message->length);
    TEST_ASSERT_EQUAL_UINT8_ARRAY(message.buffer.data(), result.message->buffer.data(), message.length);
}

void test_usb_midi_codec_reassembles_fragmented_sysex() {
    ESP32_S3_USBMidiCodec codec;
    const ESP32_S3_USBMidiCodec::Packet first = {0x04, 0xF0, 0x7D, 0x01};
    const ESP32_S3_USBMidiCodec::Packet middle = {0x04, 0x02, 0x03, 0x04};
    const ESP32_S3_USBMidiCodec::Packet last = {0x06, 0x05, 0xF7, 0x00};

    TEST_ASSERT_FALSE(codec.decodePacket(first).message.has_value());
    TEST_ASSERT_FALSE(codec.decodePacket(middle).message.has_value());
    const auto result = codec.decodePacket(last);

    TEST_ASSERT_TRUE(result.message.has_value());
    TEST_ASSERT_EQUAL_UINT8(8, result.message->length);
    const uint8_t expected[] = {0xF0, 0x7D, 0x01, 0x02, 0x03, 0x04, 0x05, 0xF7};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, result.message->buffer.data(), sizeof(expected));
}

void test_usb_midi_codec_preserves_sysex_across_realtime_message() {
    ESP32_S3_USBMidiCodec codec;
    const ESP32_S3_USBMidiCodec::Packet first = {0x04, 0xF0, 0x7D, 0x01};
    const ESP32_S3_USBMidiCodec::Packet realtime = {0x0F, 0xF8, 0x00, 0x00};
    const ESP32_S3_USBMidiCodec::Packet last = {0x06, 0x02, 0xF7, 0x00};

    TEST_ASSERT_FALSE(codec.decodePacket(first).message.has_value());
    const auto clock = codec.decodePacket(realtime);
    TEST_ASSERT_TRUE(clock.message.has_value());
    TEST_ASSERT_EQUAL_UINT8(0xF8, clock.message->buffer[0]);
    const auto result = codec.decodePacket(last);
    TEST_ASSERT_TRUE(result.message.has_value());
    TEST_ASSERT_EQUAL_UINT8(5, result.message->length);
}

namespace {
struct MidiInput {
    const uint8_t* bytes;
    size_t remaining;
    size_t available() const { return remaining; }
    int read() { --remaining; return *bytes++; }
};
}

void test_midi_stream_retains_partial_message_and_running_status() {
    MidiStreamParser parser;
    const uint8_t first[] = {0x90, 60, 0xF8};
    MidiInput input{first, sizeof(first)};
    const auto clock = parser.read(input);
    TEST_ASSERT_TRUE(clock.has_value());
    TEST_ASSERT_EQUAL_HEX8(0xF8, clock->buffer[0]);
    TEST_ASSERT_FALSE(parser.read(input).has_value());

    const uint8_t next[] = {100, 61, 101, 0xF6, 62, 102};
    input = {next, sizeof(next)};
    const auto note = parser.read(input);
    TEST_ASSERT_TRUE(note.has_value());
    const uint8_t expected[] = {0x90, 60, 100};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, note->buffer.data(), sizeof(expected));
    const auto running = parser.read(input);
    TEST_ASSERT_TRUE(running.has_value());
    const uint8_t expectedRunning[] = {0x90, 61, 101};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expectedRunning, running->buffer.data(), sizeof(expectedRunning));
    const auto tune = parser.read(input);
    TEST_ASSERT_TRUE(tune.has_value());
    TEST_ASSERT_EQUAL_HEX8(0xF6, tune->buffer[0]);
    TEST_ASSERT_FALSE(parser.read(input).has_value());
}

void test_midi_stream_recovers_after_oversized_sysex() {
    MidiStreamParser parser;
    uint8_t bytes[MAX_PACKET_LENGTH + 4]{};
    bytes[0] = 0xF0;
    bytes[MAX_PACKET_LENGTH] = 0xF7;
    bytes[MAX_PACKET_LENGTH + 1] = 0x90;
    bytes[MAX_PACKET_LENGTH + 2] = 60;
    bytes[MAX_PACKET_LENGTH + 3] = 100;
    MidiInput input{bytes, sizeof(bytes)};
    const auto note = parser.read(input);
    TEST_ASSERT_TRUE(note.has_value());
    const uint8_t expected[] = {0x90, 60, 100};
    TEST_ASSERT_EQUAL_UINT8_ARRAY(expected, note->buffer.data(), sizeof(expected));
    TEST_ASSERT_FALSE(parser.read(input).has_value());
}

void test_udp_frame_requires_one_complete_message() {
    MidiMessage message;
    message.buffer = {0xF8};
    message.length = 1;
    TEST_ASSERT_TRUE(MidiStreamParser::isCompleteMessage(message));
    message.buffer = {0xC0, 12};
    message.length = 2;
    TEST_ASSERT_TRUE(MidiStreamParser::isCompleteMessage(message));
    message.buffer = {0x90, 60, 100, 0xF8};
    message.length = 4;
    TEST_ASSERT_FALSE(MidiStreamParser::isCompleteMessage(message));
    message.length = 2;
    TEST_ASSERT_FALSE(MidiStreamParser::isCompleteMessage(message));
    message.buffer = {0xF0, 0x7D, 0xF7};
    message.length = 3;
    TEST_ASSERT_TRUE(MidiStreamParser::isCompleteMessage(message));
    message.buffer[2] = 0;
    TEST_ASSERT_FALSE(MidiStreamParser::isCompleteMessage(message));
    message.length = MAX_PACKET_LENGTH + 1;
    TEST_ASSERT_FALSE(MidiStreamParser::isCompleteMessage(message));
}

int main(int, char**) {
    UNITY_BEGIN();
    RUN_TEST(test_sysex_constructor_creates_complete_packet);
    RUN_TEST(test_sysex_error_includes_request_message_id_before_error_code);
    RUN_TEST(test_incomplete_sysex_has_no_payload);
    RUN_TEST(test_sysex_payload_is_bounded_to_packet_capacity);
    RUN_TEST(test_crc_detects_record_corruption);
    RUN_TEST(test_usb_midi_codec_round_trips_note_on);
    RUN_TEST(test_usb_midi_codec_reassembles_fragmented_sysex);
    RUN_TEST(test_usb_midi_codec_preserves_sysex_across_realtime_message);
    RUN_TEST(test_midi_stream_retains_partial_message_and_running_status);
    RUN_TEST(test_midi_stream_recovers_after_oversized_sysex);
    RUN_TEST(test_udp_frame_requires_one_complete_message);
    return UNITY_END();
}