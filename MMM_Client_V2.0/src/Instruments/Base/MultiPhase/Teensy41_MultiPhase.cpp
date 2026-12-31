#include "Config.h"
#if defined(PLATFORM_TEENSY41) && defined(CFG_INSTRUMENT_MULTIPHASE) && defined(CFG_COMPONENT_MULTIPHASE) && defined(CFG_COMPONENT_PWM)

#include "Instruments/Base/MultiPhase/Teensy41_MultiPhase.h"
#include "Instruments/Components/InterruptTimer.h"
#include "Arduino.h"
#include "Distributors/Distributor.h"
#include <bitset>

namespace {
struct InterruptLock {
    InterruptLock() { noInterrupts(); }
    ~InterruptLock() { interrupts(); }
};
}

constexpr uint8_t pwmPins[] = {CFG_PINS_INSTRUMENT_PWM};
constexpr uint8_t numPwmPins = sizeof(pwmPins) / sizeof(pwmPins[0]);
// Each instrument owns one enable pin followed by its phase output pins
constexpr uint8_t pinsPerInstrument = CFG_MULTIPHASE_WAVE_TABLE_OUTPUTS + 1;
static_assert(numPwmPins >= HardwareConfig::MAX_NUM_INSTRUMENTS * pinsPerInstrument,
              "CFG_PINS_INSTRUMENT_PWM must provide an enable pin plus every phase pin for each instrument");
constexpr uint8_t wavetable[CFG_MULTIPHASE_WAVE_TABLE_STEPS][CFG_MULTIPHASE_WAVE_TABLE_OUTPUTS] = CFG_MULTIPHASE_WAVE_TABLE;

// Define static member variables
std::array<uint8_t, CFG_NUM_INSTRUMENTS> Teensy41_MultiPhase::m_activeNotes = {};
std::array<uint8_t, CFG_NUM_INSTRUMENTS> Teensy41_MultiPhase::m_currentState = {};

Teensy41_MultiPhase::Teensy41_MultiPhase() : InstrumentControllerBase()
{
    //Setup pins
    for(uint8_t i=0; i <numPwmPins; i++){
        pinMode(pwmPins[i], OUTPUT);
    }

    delay(500); // Wait a half second for safety

    // Setup timer hardware and register the base tick callback. If a
    // specialized subclass (like StepSwPWM) wants to take ownership it can
    // call InterruptTimer::setCallback() to replace this handler.
    InterruptTimer::initialize(CFG_TIMER_RESOLUTION_US, nullptr);
    InterruptTimer::setCallback(tick);

}

void Teensy41_MultiPhase::reset(uint8_t instrument)
{
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS) return;
    stopNote(instrument, 0, 0, 0);
}

void Teensy41_MultiPhase::resetAll()
{
    stopAll();
}

void Teensy41_MultiPhase::playNote(uint8_t instrument, uint8_t note, uint8_t velocity,  uint8_t channel)
{
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS || note > 127 || channel >= Midi::NUM_CH) return;

    // Pitch bend uses floating point math, so it is done before interrupts are disabled
    const auto period = m_swNoteScheduler.periodForNote(note, channel);

    const uint32_t now = millis();
    m_lastChannel[instrument] = channel;
    m_noteStartTime[instrument] = now;
    InterruptLock lock;
    m_swNoteScheduler.start(instrument, period, now, !m_numActiveNotes);
    if (!m_activeNotes[instrument]) ++m_numActiveNotes;
    m_activeNotes[instrument] = (MSB_BITMASK | note);
    digitalWrite(pwmPins[instrument * pinsPerInstrument], HIGH); // Start pin HIGH to begin waveform
    return;
}

void Teensy41_MultiPhase::stopNote(uint8_t instrument, uint8_t note, uint8_t velocity,  uint8_t channel)
{
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS) return;
    InterruptLock lock;

    if (m_activeNotes[instrument]) --m_numActiveNotes;
    m_lastDistributor[instrument] = nullptr;
    m_lastChannel[instrument] = NONE;
    m_noteStartTime[instrument] = 0;
    m_activeNotes[instrument] = 0;
    m_swNoteScheduler.stop(instrument);
    //m_currentState[instrument] = 0;  // Reset state f wavetable

    for(uint8_t output=0; output < CFG_MULTIPHASE_WAVE_TABLE_OUTPUTS+1; output++){
        digitalWrite(pwmPins[instrument * pinsPerInstrument + output], LOW);
    }
    
    return;
}

void Teensy41_MultiPhase::stopAll(){
    InterruptLock lock;

    m_numActiveNotes = 0;
    m_lastDistributor.fill(nullptr);
    m_lastChannel.fill(NONE);
    m_noteStartTime.fill(0);
    m_activeNotes = {};
    m_swNoteScheduler.stopAll();
    //m_currentState = {};

    for(uint8_t i = 0; i < numPwmPins; i++){
        digitalWrite(pwmPins[i], LOW);
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//Tick
////////////////////////////////////////////////////////////////////////////////////////////////////

/*
Called by the timer interrupt at the specified resolution.  Because this is called extremely often,
it's crucial that any computations here be kept to a minimum!
*/
void Teensy41_MultiPhase::tick()
{
    if (!m_numActiveNotes) return;
    for (uint8_t i = 0; i < HardwareConfig::MAX_NUM_INSTRUMENTS; ++i) {
        if (m_swNoteScheduler.advance(i)) {
            updatePhase(i);
        }
    }
}


#ifdef ARDUINO_ARCH_ESP32
void ICACHE_RAM_ATTR Teensy41_MultiPhase::updatePhase(uint8_t instrument)
#else
void Teensy41_MultiPhase::updatePhase(uint8_t instrument)
#endif
{
    //Pulse the control pin
    m_currentState[instrument]+=1; if (m_currentState[instrument]>=CFG_MULTIPHASE_WAVE_TABLE_STEPS) m_currentState[instrument]=0;
    for(uint8_t output=0; output < CFG_MULTIPHASE_WAVE_TABLE_OUTPUTS; output++){
        bool pinState = (wavetable[m_currentState[instrument]][output]);
        digitalWrite(pwmPins[instrument * pinsPerInstrument + output + 1], pinState);
    }
}
// #pragma GCC pop_options (Legacy)

////////////////////////////////////////////////////////////////////////////////////////////////////
//Getters and Setters
////////////////////////////////////////////////////////////////////////////////////////////////////

uint8_t Teensy41_MultiPhase::getNumActiveNotes(uint8_t instrument)
{
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS) return 0;
    return (m_activeNotes[instrument] != 0) ? 1 : 0;
}
 
bool Teensy41_MultiPhase::isNoteActive(uint8_t instrument, uint8_t note)
{
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS || note > 127) return false;
    //The MSB flags an active note, so an idle instrument never matches
    return m_activeNotes[instrument] == (MSB_BITMASK | note);
}

void Teensy41_MultiPhase::setPitchBend(uint8_t channel, uint16_t bend){
    m_swNoteScheduler.setPitchBend<InterruptLock>(channel, bend, Device::Vibrato, m_activeNotes, m_lastChannel);
}

void Teensy41_MultiPhase::setControlChange(uint8_t channel, uint8_t controller, uint8_t value) {
    m_swNoteScheduler.setControlChange(channel, controller, value);
}

#ifdef CFG_VIBRATO_ENABLED
void Teensy41_MultiPhase::periodic() {
    checkInstrumentTimeouts();
    if (m_numActiveNotes) m_swNoteScheduler.updateVibrato<InterruptLock>(millis(), Device::Vibrato, m_activeNotes, m_lastChannel);
}
#endif

////////////////////////////////////////////////////////////////////////////////////////////////////
// Timeout Tracking Functions
////////////////////////////////////////////////////////////////////////////////////////////////////

void Teensy41_MultiPhase::checkInstrumentTimeouts() {
    // Only check timeouts if a timeout is configured
    if (CFG_NOTE_TIMEOUT_MS == 0) return;
    
    uint32_t currentTime = millis();
    for (uint8_t i = 0; i < CFG_NUM_INSTRUMENTS; i++) {
        // Check if instrument is active and has timed out
        if (m_activeNotes[i] != 0 && 
            (currentTime - m_noteStartTime[i]) > CFG_NOTE_TIMEOUT_MS) {
            // Stop the note due to timeout
            stopNote(i, 0, 0, 0);
        }
    }
}

#endif // PLATFORM_TEENSY41 && CFG_INSTRUMENT_MULTIPHASE && CFG_COMPONENT_MULTIPHASE && CFG_COMPONENT_PWM