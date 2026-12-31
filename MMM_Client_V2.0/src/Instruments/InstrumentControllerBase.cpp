#include "InstrumentControllerBase.h"
#include "Config.h"

////////////////////////////////////////////////////////////////////////////////////////////////////
//Getters and Setters
////////////////////////////////////////////////////////////////////////////////////////////////////

void InstrumentControllerBase::setKeyPressure(uint8_t channel, uint8_t note, uint8_t velocity){
    // Default implementation does nothing - derived classes should override if needed
}
void InstrumentControllerBase::setPitchBend(uint8_t channel,uint16_t bend){
    // Default implementation does nothing - derived classes should override if needed
}
void InstrumentControllerBase::setProgramChange(uint8_t channel, uint8_t value){
    // Default implementation does nothing - derived classes should override if needed
}
void InstrumentControllerBase::setChannelPressure(uint8_t channel, uint8_t value){
    // Default implementation does nothing - derived classes should override if needed
}
void InstrumentControllerBase::setControlChange(uint8_t channel, uint8_t controller, uint8_t value){
    // Default implementation does nothing - derived classes should override if needed
}

////////////////////////////////////////////////////////////////////////////////////////////////////
//Distributor Tracking Functions
////////////////////////////////////////////////////////////////////////////////////////////////////

bool InstrumentControllerBase::hasNote(uint8_t instrument, uint8_t note, uint8_t channel, const Distributor* distributor) {
    return getLastDistributor(instrument) == distributor && getLastChannel(instrument) == channel
        && isNoteActive(instrument, note);
}

bool InstrumentControllerBase::stopNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel, const Distributor* distributor) {
    if (!hasNote(instrument, note, channel, distributor)) return false;
    stopNote(instrument, note, velocity, channel);
    return true;
}

void InstrumentControllerBase::stopNotes(const Distributor* distributor, uint8_t channel) {
    for (uint8_t i = 0; i < HardwareConfig::MAX_NUM_INSTRUMENTS; ++i) {
        if (distributor && m_lastDistributor[i] != distributor) continue;
        if (channel != NONE && m_lastChannel[i] != channel) continue;
        if (getNumActiveNotes(i)) reset(i);
        setLastDistributor(i, nullptr, NONE);
    }
}

void InstrumentControllerBase::checkInstrumentTimeouts(){
    // Default implementation does nothing - derived classes should override if needed
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// LED Helper Functions - Default Implementations
////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef CFG_EXTRA_ADDRESSABLE_LEDS
#include "Extras/AddrLED.h"

void InstrumentControllerBase::setupLEDs(){ AddrLED::get().setup(); }
void InstrumentControllerBase::resetLEDs(){ AddrLED::get().reset(); }
#else

void InstrumentControllerBase::setupLEDs() {}
void InstrumentControllerBase::resetLEDs() {}
#endif

void InstrumentControllerBase::setInstrumentLedOn(uint8_t instrument, uint8_t channel, uint8_t note, uint8_t velocity) {}
void InstrumentControllerBase::setInstrumentLedOff(uint8_t instrument) {}

