// SwNoteScheduler.h
//
// Software-based note scheduler for handling note periods, pitch bends, and vibrato.
//



#pragma once

#include "Instruments/Components/NoteTable.h"
#include <cstddef>

class SwNoteScheduler {

private:

    // Number of transitions per cycle for PWM notes.
    #ifdef CFG_PWM_NOTES_DOUBLE
    static constexpr uint32_t transitionsPerCycle = 2;
    #else
    static constexpr uint32_t transitionsPerCycle = 1;
    #endif

    // Current pitch bend for each MIDI channel.
    std::array<uint16_t, Midi::NUM_CH> m_bend = [] {
        std::array<uint16_t, Midi::NUM_CH> bend{};
        for (auto& value : bend) value = Midi::CTRL_CENTER;
        return bend;
    }();

    // Current period and phase for each instrument slot.
    std::array<uint32_t, HardwareConfig::MAX_NUM_INSTRUMENTS> m_period{};
    std::array<uint32_t, HardwareConfig::MAX_NUM_INSTRUMENTS> m_phase{};

    // Vibrato state for each channel and instrument slot, if enabled.
    #ifdef CFG_VIBRATO_ENABLED
    std::array<NoteTables::VibratoChannel, Midi::NUM_CH> m_vibrato{};
    std::array<uint32_t, HardwareConfig::MAX_NUM_INSTRUMENTS> m_basePeriod{};
    std::array<uint32_t, HardwareConfig::MAX_NUM_INSTRUMENTS> m_vibratoPhase{};
    uint32_t m_lastVibratoMs = 0;
    #endif

public:

    // Advances the note scheduler for the given slot. Returns true if the note period has changed.
    bool advance(uint8_t slot) {
        return NoteTables::advancePeriodQ8(m_period[slot], m_phase[slot]);
    }

    // Returns the period for the given note and channel, accounting for pitch bend.
    uint32_t periodForNote(uint8_t note, uint8_t channel) const {
        return NoteTables::notePeriodQ8<transitionsPerCycle>(note, m_bend[channel]);
    }

    // Sets the note for the given slot with the specified period and timing information.
    void start(uint8_t slot, uint32_t period, [[maybe_unused]] uint32_t now, [[maybe_unused]] bool firstNote) {

        #ifdef CFG_VIBRATO_ENABLED
        if (firstNote) m_lastVibratoMs = now;
        m_basePeriod[slot] = period;
        m_vibratoPhase[slot] = 0;
        #endif

        m_period[slot] = period;
        m_phase[slot] = 0;
    }

    // Stops the note for the given slot.
    void stop(uint8_t slot) {
        m_period[slot] = 0;
        m_phase[slot] = 0;
    }


    // Stops all notes and resets the scheduler state.
    void stopAll() {
        m_bend.fill(Midi::CTRL_CENTER);
        m_period.fill(0);
        m_phase.fill(0);
    }

    // Sets the pitch bend for the given channel and updates active notes accordingly.
    template<class InterruptLock, std::size_t Slots>
    void setPitchBend(uint8_t channel, uint16_t bend, [[maybe_unused]] bool vibratoEnabled,
                      const std::array<uint8_t, Slots>& activeNotes,
                      const std::array<uint8_t, NUM_Instruments>& channels) {
        if (channel >= Midi::NUM_CH) return;
        m_bend[channel] = bend;
        for (std::size_t slot = 0; slot < Slots; ++slot) {
            if (!activeNotes[slot] || channels[slot] != channel) continue;
            uint32_t period = periodForNote(activeNotes[slot] & ~MSB_BITMASK, channel);

            #ifdef CFG_VIBRATO_ENABLED
            m_basePeriod[slot] = period;
            if (vibratoEnabled) period = m_vibrato[channel].periodQ8(period, m_vibratoPhase[slot], 0);
            #endif

            // Compute before masking interrupts; only publish the new period under the lock.
            InterruptLock lock;
            m_period[slot] = period;
        }
    }

    // Handles a MIDI control change message.
    void setControlChange([[maybe_unused]] uint8_t channel, [[maybe_unused]] uint8_t controller, [[maybe_unused]] uint8_t value) {
        
        #ifdef CFG_VIBRATO_ENABLED
        if (channel < Midi::NUM_CH) m_vibrato[channel].controlChange(controller, value);
        #endif
    }

    // Updates the vibrato for all active notes if enabled.
    #ifdef CFG_VIBRATO_ENABLED
    template<class InterruptLock, std::size_t Slots>
    void updateVibrato(uint32_t now, bool enabled, const std::array<uint8_t, Slots>& activeNotes,
                       const std::array<uint8_t, NUM_Instruments>& channels) {
        const uint32_t elapsed = now - m_lastVibratoMs;
        if (!elapsed) return;
        m_lastVibratoMs = now;

        for (std::size_t slot = 0; slot < Slots; ++slot) {
            if (!activeNotes[slot]) continue;
            const uint32_t base = m_basePeriod[slot];
            const uint32_t period = enabled
                ? m_vibrato[channels[slot]].periodQ8(base, m_vibratoPhase[slot], elapsed) : base;
            if (period == m_period[slot]) continue;
            InterruptLock lock;
            m_period[slot] = period;
        }
    }
    #endif
};
