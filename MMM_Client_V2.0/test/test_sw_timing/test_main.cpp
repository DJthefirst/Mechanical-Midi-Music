#define CFG_TIMER_RESOLUTION_US 1
#define CFG_VIBRATO_ENABLED

#include <unity.h>

#include "Instruments/Components/SwNoteScheduler.h"

#include <cmath>
#include <cstdint>

namespace {

double averageFrequency(uint32_t periodQ8, uint32_t resolutionUs) {
    return 1000000.0 * NoteTables::PERIOD_FRACTION_SCALE /
        (2.0 * periodQ8 * resolutionUs);
}

double simulateFrequency(uint32_t periodQ8, uint32_t resolutionUs, uint32_t edges) {
    uint32_t phaseQ8 = 0;
    uint32_t edgeCount = 0;
    uint64_t elapsedTicks = 0;

    while (edgeCount < edges) {
        ++elapsedTicks;
        if (NoteTables::advancePeriodQ8(periodQ8, phaseQ8)) {
            ++edgeCount;
        }
        TEST_ASSERT_LESS_THAN_UINT32(periodQ8, phaseQ8);
    }

    const double averageEdgeTicks =
        static_cast<double>(elapsedTicks) / static_cast<double>(edges);
    return 1000000.0 / (2.0 * averageEdgeTicks * resolutionUs);
}

double equalTemperamentFrequency(uint8_t note) {
    return 440.0 * std::pow(2.0, (static_cast<int>(note) - 69) / 12.0);
}

double centsError(double actualFrequency, double expectedFrequency) {
    return 1200.0 * std::log2(actualFrequency / expectedFrequency);
}

double largestAbsoluteError(uint8_t firstNote, uint8_t lastNote, uint32_t resolutionUs) {
    double largest = 0.0;
    for (uint16_t note = firstNote; note <= lastNote; ++note) {
        const uint32_t periodQ8 = NoteTables::applyPitchBendToNoteQ8(
            static_cast<uint8_t>(note), Midi::CTRL_CENTER, resolutionUs);
        const double error = std::fabs(centsError(
            averageFrequency(periodQ8, resolutionUs),
            equalTemperamentFrequency(static_cast<uint8_t>(note))));
        if (error > largest) {
            largest = error;
        }
    }
    return largest;
}

} // namespace

void setUp() {}
void tearDown() {}

void test_fractional_scheduler_uses_adjacent_tick_intervals() {
    const uint32_t periodQ8 =
        NoteTables::applyPitchBendToNoteQ8(69, Midi::CTRL_CENTER, 8);
    uint32_t phaseQ8 = 0;
    uint32_t ticksSinceEdge = 0;
    uint32_t shortestInterval = UINT32_MAX;
    uint32_t longestInterval = 0;
    uint32_t edges = 0;

    while (edges < 256) {
        ++ticksSinceEdge;
        if (!NoteTables::advancePeriodQ8(periodQ8, phaseQ8)) continue;
        if (ticksSinceEdge < shortestInterval) shortestInterval = ticksSinceEdge;
        if (ticksSinceEdge > longestInterval) longestInterval = ticksSinceEdge;
        ticksSinceEdge = 0;
        ++edges;
    }

    TEST_ASSERT_EQUAL_UINT32(142, shortestInterval);
    TEST_ASSERT_EQUAL_UINT32(143, longestInterval);
}

void test_fractional_scheduler_preserves_q8_average() {
    const uint32_t periodQ8 =
        NoteTables::applyPitchBendToNoteQ8(69, Midi::CTRL_CENTER, 8);
    const double expected = averageFrequency(periodQ8, 8);
    const double simulated = simulateFrequency(periodQ8, 8, 256);

    TEST_ASSERT_TRUE(std::fabs(simulated - expected) < 0.000001);
}

void test_transition_modes_preserve_instrument_event_frequency() {
    const uint32_t bothEdgesPeriodQ8 =
        NoteTables::applyPitchBendToNoteQ8(69, Midi::CTRL_CENTER, 8, 1);
    const uint32_t risingEdgePeriodQ8 =
        NoteTables::applyPitchBendToNoteQ8(69, Midi::CTRL_CENTER, 8, 2);

    const double bothEdgesEventFrequency =
        1000000.0 * NoteTables::PERIOD_FRACTION_SCALE /
        (bothEdgesPeriodQ8 * 8.0);
    const double risingEdgeEventFrequency = averageFrequency(risingEdgePeriodQ8, 8);

    TEST_ASSERT_TRUE(std::fabs(bothEdgesEventFrequency - 440.0) < 0.01);
    TEST_ASSERT_TRUE(std::fabs(risingEdgeEventFrequency - 440.0) < 0.01);
}

void test_fractional_accuracy_at_teensy_resolution() {
    TEST_ASSERT_TRUE(largestAbsoluteError(0, 127, 1) < 0.07);
    TEST_ASSERT_TRUE(largestAbsoluteError(12, 71, 1) < 0.004);
    TEST_ASSERT_TRUE(largestAbsoluteError(12, 119, 1) < 0.04);
}

void test_fractional_accuracy_at_esp32_resolution() {
    TEST_ASSERT_TRUE(largestAbsoluteError(0, 127, 8) < 0.65);
    TEST_ASSERT_TRUE(largestAbsoluteError(12, 71, 8) < 0.02);
    TEST_ASSERT_TRUE(largestAbsoluteError(12, 119, 8) < 0.28);
}

void test_fractional_pitch_bend_tracks_configured_range() {
    const double centerFrequency = averageFrequency(
        NoteTables::applyPitchBendToNoteQ8(69, 0x2000, 8), 8);
    const double downFrequency = averageFrequency(
        NoteTables::applyPitchBendToNoteQ8(69, 0x0000, 8), 8);
    const double upFrequency = averageFrequency(
        NoteTables::applyPitchBendToNoteQ8(69, 0x3FFF, 8), 8);

    // Compare each rounded Q8 period to A4, not to another rounded period.
    TEST_ASSERT_TRUE(std::fabs(centsError(centerFrequency, 440.0)) < 0.025);
    const double downCents = centsError(downFrequency, 440.0);
    const double upCents = centsError(upFrequency, 440.0);
    const double rangeCents = 100.0 * CFG_PITCH_BEND_DEPTH_SEMITONES;
    TEST_ASSERT_TRUE(std::fabs(downCents + rangeCents) < 0.05);
    TEST_ASSERT_TRUE(std::fabs(upCents - rangeCents * 8191.0 / 8192.0) < 0.1);
}

void test_vibrato_tracks_bent_period_in_semitones() {
    NoteTables::VibratoChannel channel;
    channel.controlChange(MidiCC::ModulationWheel, 127);
    for (uint32_t resolution : {1u, 8u}) {
        const uint32_t base = NoteTables::applyPitchBendToNoteQ8(60, 0x3000, resolution);
        uint32_t phase = 0;
        const auto high = channel.periodQ8(base, phase, 50);
        TEST_ASSERT_EQUAL_UINT32(base, channel.periodQ8(base, phase, 50));
        const auto low = channel.periodQ8(base, phase, 50);
        TEST_ASSERT_EQUAL_UINT32(base, channel.periodQ8(base, phase, 50));
        const double cents = 100.0 * CFG_VIBRATO_DEPTH_SEMITONES;
        TEST_ASSERT_TRUE(std::fabs(centsError(base, high) - cents) < 0.1);
        TEST_ASSERT_TRUE(std::fabs(centsError(base, low) + cents) < 0.1);
    }
}

void test_vibrato_controls_and_elapsed_time() {
    NoteTables::VibratoChannel channel;
    const uint32_t base = NoteTables::notePeriodQ8<2>(69, Midi::CTRL_CENTER);
    uint32_t phase = 0;
    TEST_ASSERT_EQUAL_UINT32(base, channel.periodQ8(base, phase, 50));
    channel.controlChange(MidiCC::ModulationWheel, 127);
    channel.controlChange(MidiCC::VibratoRate, 127);
    const auto peak = channel.periodQ8(base, phase, 225);
    TEST_ASSERT_LESS_THAN_UINT32(base, peak);
    channel.controlChange(MidiCC::ModulationWheel, 64);
    const auto partial = channel.periodQ8(base, phase, 100);
    TEST_ASSERT_TRUE(peak < partial && partial < base);
    channel.controlChange(MidiCC::VibratoRate, 64);
    TEST_ASSERT_EQUAL_UINT32(partial, channel.periodQ8(base, phase, 200));
    channel.controlChange(MidiCC::VibratoRate, 0);
    TEST_ASSERT_EQUAL_UINT32(base, channel.periodQ8(base, phase, 1));
}

void test_timing_retunes_an_active_slot_without_restarting_phase() {
    struct NoInterruptLock {};
    constexpr uint8_t note = 69;
    constexpr uint8_t channel = 1;
    SwNoteScheduler timing;
    const auto center = timing.periodForNote(note, channel);
    timing.start(0, center, 100, true);
    TEST_ASSERT_FALSE(timing.advance(0));

    const std::array<uint8_t, 1> activeNotes{MSB_BITMASK | note};
    std::array<uint8_t, NUM_Instruments> channels{};
    channels[0] = channel;
    timing.setPitchBend<NoInterruptLock>(channel, 0x3FFF, false, activeNotes, channels);

    const auto bent = timing.periodForNote(note, channel);
    TEST_ASSERT_LESS_THAN_UINT32(center, bent);
    TEST_ASSERT_EQUAL_UINT32(center, timing.periodForNote(note, 0));
    const auto scale = NoteTables::PERIOD_FRACTION_SCALE;
    const auto edgeTick = (bent + scale - 1) / scale;
    for (uint32_t tick = 2; tick < edgeTick; ++tick) TEST_ASSERT_FALSE(timing.advance(0));
    TEST_ASSERT_TRUE(timing.advance(0));

    timing.stopAll();
    TEST_ASSERT_FALSE(timing.advance(0));
    TEST_ASSERT_EQUAL_UINT32(center, timing.periodForNote(note, channel));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_fractional_scheduler_uses_adjacent_tick_intervals);
    RUN_TEST(test_fractional_scheduler_preserves_q8_average);
    RUN_TEST(test_transition_modes_preserve_instrument_event_frequency);
    RUN_TEST(test_fractional_accuracy_at_teensy_resolution);
    RUN_TEST(test_fractional_accuracy_at_esp32_resolution);
    RUN_TEST(test_fractional_pitch_bend_tracks_configured_range);
    RUN_TEST(test_vibrato_tracks_bent_period_in_semitones);
    RUN_TEST(test_vibrato_controls_and_elapsed_time);
    RUN_TEST(test_timing_retunes_an_active_slot_without_restarting_phase);
    return UNITY_END();
}
