#include "Config.h"
#include "Extras/AddrLED.h"
#include "Instruments/DJthefirst/Dulcimer.h"
#include "Arduino.h"

#if (defined(PLATFORM_TEENSY41) || defined(PLATFORM_ESP32)) && defined(CFG_INSTRUMENT_DULCIMER) && defined(CFG_COMPONENT_SHIFTREGISTER)

// Static member definitions
IShiftRegister<NUM_REG1_OUTPUTS>* Dulcimer::m_shiftReg1 = nullptr;
IShiftRegister<NUM_REG2_OUTPUTS>* Dulcimer::m_shiftReg2 = nullptr;

Dulcimer::Dulcimer() 
{
    // Create shift register instances using factory
    m_shiftReg1 = ShiftRegisterFactory::create<NUM_REG1_OUTPUTS>(
        CFG_PINS_INSTRUMENT_ShiftRegister1);
    m_shiftReg2 = ShiftRegisterFactory::create<NUM_REG2_OUTPUTS>(
        CFG_PINS_INSTRUMENT_ShiftRegister2);
    
    // Initialize shift registers
    m_shiftReg1->init();
    m_shiftReg2->init();
    
    // Setup LEDs
    setupLEDs();
    
    delay(500); // Wait a half second for safety
}

void Dulcimer::periodic() {
    checkSolenoidTimeouts();
}

void Dulcimer::checkSolenoidTimeouts() {
    if (m_activeOutputs.none()) return;
    const uint32_t currentTime = millis();
    bool changed = false;
    for (uint8_t i = 0; i < NUM_OUTPUTS; i++) {
        if (m_activeOutputs[i] && currentTime - m_outputStartTime[i] >= CFG_NOTE_TIMEOUT_MS) {
            releaseOutput(i);
            changed = true;
        }
    }
    if (changed) flushOutputs();
}

void Dulcimer::playNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel)
{
    playNote(instrument, note, velocity, channel, nullptr);
}

void Dulcimer::playNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel, const Distributor* owner)
{
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS || note > 127 || channel >= Midi::NUM_CH) return;

    // Calculate note position
    uint8_t notePos = NOTE_TO_SHIFT_REG_OUTPUT[note];

    // Check if note is maped to an output
    if (NOTE_TO_SHIFT_REG_OUTPUT[note] == 0) return;
    notePos--; // Decrement notePos by 1 to convert from 1-based to 0-based indexing

    m_activeOutputs.set(notePos);
    m_owners[notePos] = owner;
    m_channels[notePos] = channel;
    m_outputStartTime[notePos] = millis();
    
    // Turn on the appropriate solenoid
    if (notePos < NUM_REG1_OUTPUTS) {
        m_shiftReg1->setOutputEnabled(notePos, true);
    } else if (notePos >= NUM_REG1_OUTPUTS && notePos < NUM_OUTPUTS) {
        m_shiftReg2->setOutputEnabled(notePos - NUM_REG1_OUTPUTS, true);
    }
    
    flushOutputs();
    setInstrumentLedOn(notePos, channel, note, velocity);
}

void Dulcimer::stopNote(uint8_t instrument, uint8_t note, uint8_t velocity, uint8_t channel)
{
    if (!isNoteActive(instrument, note)) return;
    releaseOutput(NOTE_TO_SHIFT_REG_OUTPUT[note] - 1);
    flushOutputs();
}

bool Dulcimer::hasNote(uint8_t instrument, uint8_t note, uint8_t channel, const Distributor* distributor) {
    if (!isNoteActive(instrument, note)) return false;
    const uint8_t output = NOTE_TO_SHIFT_REG_OUTPUT[note] - 1;
    return m_owners[output] == distributor && m_channels[output] == channel;
}

void Dulcimer::stopNotes(const Distributor* distributor, uint8_t channel) {
    bool changed = false;
    for (uint8_t i = 0; i < NUM_OUTPUTS; ++i) {
        if (!m_activeOutputs[i] || (distributor && m_owners[i] != distributor)) continue;
        if (channel != NONE && m_channels[i] != channel) continue;
        releaseOutput(i);
        changed = true;
    }
    if (changed) flushOutputs();
}

void Dulcimer::releaseOutput(uint8_t output) {
    if (output < NUM_REG1_OUTPUTS) m_shiftReg1->setOutputEnabled(output, false);
    else m_shiftReg2->setOutputEnabled(output - NUM_REG1_OUTPUTS, false);
    m_activeOutputs.reset(output);
    m_owners[output] = nullptr;
    setInstrumentLedOff(OUTPUT_REG_TO_NOTE[output]);
}

void Dulcimer::flushOutputs() {
    m_shiftReg1->update();
    m_shiftReg2->update();
}

void Dulcimer::reset(uint8_t instrument) {
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS) return;
    resetAll(); // No individual instrument reset, just reset everything
}

void Dulcimer::resetAll() {
    // Disable all outputs on both shift registers
    m_shiftReg1->disableAll();
    m_shiftReg2->disableAll();
    
    flushOutputs();
    
    // Clear all tracking
    m_activeOutputs.reset();
    m_owners.fill(nullptr);
    
    // Reset LEDs
    resetLEDs();
}

void Dulcimer::stopAll() {
    resetAll();
}

uint8_t Dulcimer::getNumActiveNotes(uint8_t instrument) {
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS) return 0;
    return static_cast<uint8_t>(m_activeOutputs.count());
}

bool Dulcimer::isNoteActive(uint8_t instrument, uint8_t note) {
    if (instrument >= HardwareConfig::MAX_NUM_INSTRUMENTS || note > 127) return false;
    uint8_t notePos = NOTE_TO_SHIFT_REG_OUTPUT[note];
    if (notePos == 0) return false; // Note not mapped to an output
    return m_activeOutputs[notePos-1];
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// LED Helper Functions
////////////////////////////////////////////////////////////////////////////////////////////////////
#ifdef CFG_EXTRA_ADDRESSABLE_LEDS

void Dulcimer::setInstrumentLedOn(uint8_t instrument, uint8_t channel, uint8_t note, uint8_t velocity) {
    CHSV color = AddrLED::get().getColor(instrument, channel, note, velocity);
    AddrLED::get().turnLedOn(NOTE_TO_LED_MAP[note], color);
}

void Dulcimer::setInstrumentLedOff(uint8_t note) {
    AddrLED::get().turnLedOff(NOTE_TO_LED_MAP[note]);
}

#else
void Dulcimer::setInstrumentLedOn(uint8_t instrument, uint8_t channel, uint8_t note, uint8_t velocity) {}
void Dulcimer::setInstrumentLedOff(uint8_t note) {}
#endif

#endif // (PLATFORM_TEENSY41 || PLATFORM_ESP32) && CFG_INSTRUMENT_DULCIMER && CFG_COMPONENT_SHIFTREGISTER