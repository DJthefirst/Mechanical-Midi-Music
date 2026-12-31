#pragma once

#include "Config.h"
#include "Constants.h"
#include <cstdint>
#include <array>
#include <bitset>

// Forward declarations
class DistributionStrategy;
class Distributor;

class InstrumentControllerBase {
public:
    // Friend class for access to private members
    friend class DistributionStrategy;

protected:
    //Distributor Tracking Attributes
    std::array<const Distributor*, NUM_Instruments> m_lastDistributor = {nullptr};
    std::array<uint8_t, NUM_Instruments> m_lastChannel = {NONE};
    std::bitset<NUM_Instruments> m_activeInstruments = 0;
    std::array<uint32_t, NUM_Instruments> m_noteStartTime = {0}; // When each note started (for timeout and longest-playing tracking)

    //Local CC Effect Attributes
    uint16_t m_pitchBend[Midi::NUM_CH]; 
    uint8_t m_program[Midi::NUM_CH];
    uint8_t m_channelPressure[Midi::NUM_CH];
    
public:
    //Required Functions
    virtual void reset(uint8_t instrument) = 0;
    virtual void resetAll() = 0;
    virtual void playNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel) = 0;
    virtual void playNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel, const Distributor* distributor) {

        // If the instrument, note, or channel is in range, update the last distributor and play the note.
        if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS || note > 127 || channel >= Midi::NUM_CH) return;
        setLastDistributor(instrument, distributor, channel);
        playNote(instrument, note, velocity, channel);
    }
    virtual void stopNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel) = 0;
    // Returns true if a matching note was stopped. Override to select among overlapping voices.
    virtual bool stopNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel, const Distributor* distributor);
    virtual void stopAll() = 0;

    //Override for Polyphonic Implementaions
    virtual bool isPolyphonic() const { return false; }
    virtual bool hasNote(uint8_t instrument, uint8_t note, uint8_t channel, const Distributor* distributor);
    // A null distributor or NONE channel leaves that filter unrestricted.
    virtual void stopNotes(const Distributor* distributor, uint8_t channel);

    //Required Getters
    virtual uint8_t getNumActiveNotes(uint8_t instrument) = 0;
    virtual bool isNoteActive(uint8_t instrument, uint8_t note) = 0;
    
    // Get the instrument type at runtime
    virtual Instrument getInstrumentType() const { return Instrument::None; };
    
    //Timeout tracking functions
    virtual void checkInstrumentTimeouts();

    //Optional Setters
    virtual void setKeyPressure(uint8_t channel,uint8_t note, uint8_t velocity);
    virtual void setPitchBend(uint8_t channel, uint16_t value);
    virtual void setProgramChange(uint8_t channel, uint8_t value);
    virtual void setChannelPressure(uint8_t channel, uint8_t value);
    virtual void setControlChange(uint8_t channel, uint8_t controller, uint8_t value);

    // Optional periodic update function
    virtual void periodic() {
        checkInstrumentTimeouts();
    }

    // Return the distributor that most recently sent a note to this instrument.
    const Distributor* getLastDistributor(uint8_t instrument) {
        if (instrument < NUM_Instruments) {
            return m_lastDistributor[instrument];
        }
        return nullptr;
    }

    uint8_t getLastChannel(uint8_t instrument) {
        if (instrument < NUM_Instruments) {
            return m_lastChannel[instrument];
        }
        return NONE;
    }

    void setLastDistributor(uint8_t instrument, const Distributor* distributor, uint8_t channel) {
        if (instrument < NUM_Instruments) {
            m_lastDistributor[instrument] = distributor;
            m_lastChannel[instrument] = channel;
        }
    }

    uint32_t getNoteStartTime(uint8_t instrument) {
        if (instrument < NUM_Instruments) {
            return m_noteStartTime[instrument];
        }
        return 0;
    }

protected:
    // LED Helper Functions (can be overridden by derived classes for custom behavior)
    // These provide default implementations that work for most instruments
    virtual void setupLEDs();
    virtual void setInstrumentLedOn(uint8_t instrument, uint8_t channel, uint8_t note, uint8_t velocity);
    virtual void setInstrumentLedOff(uint8_t instrument);
    virtual void resetLEDs();
};