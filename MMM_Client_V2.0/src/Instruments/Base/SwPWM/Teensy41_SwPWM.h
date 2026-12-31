#pragma once

#include "Constants.h"
#include "Config.h"
#include "Instruments/InstrumentControllerBase.h"
#include "Device.h"
#include "Instruments/Components/SwNoteScheduler.h"
#include <cstdint>
using std::int8_t;

#ifndef INSTRUMENT_TYPE
    #define INSTRUMENT_TYPE Teensy41_SwPWM
#endif

/* Outputs a PWM signal at the Notes Frequency on each Digital IO Pin using Teensy IntervalTimer */
class Teensy41_SwPWM : public InstrumentControllerBase{
protected:
    static void Tick();
    static void togglePin(uint8_t instrument);

    //[Instrument][ActiveNote] MSB is set if note is Active the 7 LSBs are the Notes Value 
    static std::array<uint8_t,HardwareConfig::MAX_NUM_INSTRUMENTS> m_activeNotes;
    inline static volatile uint8_t m_numActiveNotes = 0;
    inline static SwNoteScheduler m_swNoteScheduler{};

    //Instrument Attributes
    static std::bitset<HardwareConfig::MAX_NUM_INSTRUMENTS> m_currentState; //IO

public:
    Teensy41_SwPWM();
    void reset(uint8_t instrument) override;
    void resetAll() override;
    void playNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel) override;
    void stopNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel) override;
    void stopAll() override;

    void setPitchBend(uint8_t channel, uint16_t value) override;
    void setControlChange(uint8_t channel, uint8_t controller, uint8_t value) override;

    Instrument getInstrumentType() const override { return Instrument::SW_PWM; }
    uint8_t getNumActiveNotes(uint8_t instrument) override;
    bool isNoteActive(uint8_t instrument, uint8_t note) override;

    //Timeout tracking functions
    void checkInstrumentTimeouts() override;
#ifdef CFG_VIBRATO_ENABLED
    void periodic() override;
#endif

};
