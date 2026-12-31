/*
 * Constants.h
 * Global constants for MIDI protocol, system configuration, and enumerations
 */

#pragma once
#include <array>
#include <cstdint>
using std::int8_t;
using std::int16_t;

////////////////////////////////////////////////////////////////////////////////////////////////////
// General Constants
////////////////////////////////////////////////////////////////////////////////////////////////////

// Bit masks
constexpr uint8_t MSB_BITMASK = 0x80;
constexpr uint8_t NONE = 0xFF; // Special value to indicate "no channel" or "no distributor"

constexpr uint8_t NUM_Channels = 16; //Multiple of 8 for bitset alignment
constexpr uint8_t NUM_Instruments = 32; //Multiple of 8 for bitset alignment

////////////////////////////////////////////////////////////////////////////////////////////////////
// MIDI Constants
////////////////////////////////////////////////////////////////////////////////////////////////////

namespace Midi {

    // MIDI message types
    constexpr uint8_t NoteOff            = 0x80;
    constexpr uint8_t NoteOn             = 0x90;
    constexpr uint8_t KeyPressure        = 0xA0;
    constexpr uint8_t ControlChange      = 0xB0;
    constexpr uint8_t ProgramChange      = 0xC0;
    constexpr uint8_t ChannelPressure    = 0xD0;
    constexpr uint8_t PitchBend          = 0xE0;
    constexpr uint8_t SysCommon          = 0xF0;

    // System Common MIDI message types
    constexpr uint8_t SysEx    = 0x0;
    constexpr uint8_t SysExEnd = 0x7;
    constexpr uint8_t SysStop  = 0xC;
    constexpr uint8_t SysReset = 0xF;

    //MIDI Constants
    constexpr uint16_t CTRL_CENTER = 0x2000;
    constexpr uint8_t NUM_CH = 16;
}

// Control Change controller types (handled across all active channels)
namespace MidiCC {
    constexpr uint8_t BankSelect = 0;
    constexpr uint8_t ModulationWheel = 1;
    constexpr uint8_t BreathControl = 2;
    constexpr uint8_t FootPedal = 4;
    constexpr uint8_t PortamentoTime = 5;
    constexpr uint8_t Volume = 7;
    constexpr uint8_t Pan = 10;
    constexpr uint8_t Expression = 11;
    constexpr uint8_t EffectCtrl_1 = 12;
    constexpr uint8_t EffectCtrl_2 = 13;
    constexpr uint8_t DamperPedal = 64;
    constexpr uint8_t Portamento = 65;
    constexpr uint8_t Sostenuto = 66;
    constexpr uint8_t SoftPedal = 67;
    constexpr uint8_t Legato = 68;
    constexpr uint8_t Hold2 = 69;

    constexpr uint8_t SoundVariation = 70;
    constexpr uint8_t SoundTimbre = 71;
    constexpr uint8_t SoundReleaseTime = 72;
    constexpr uint8_t SoundAttackTime = 73;
    constexpr uint8_t SoundBrightness = 74;
    constexpr uint8_t SoundControl6 = 75;
    constexpr uint8_t SoundControl7 = 76;
    constexpr uint8_t VibratoRate = SoundControl7;
    constexpr uint8_t SoundControl8 = 77;
    constexpr uint8_t SoundControl9 = 78;
    constexpr uint8_t SoundControl10 = 79;

    constexpr uint8_t ReverbLevel = 91;
    constexpr uint8_t TremoloLevel = 92;
    constexpr uint8_t ChorusLevel = 93;
    constexpr uint8_t DetuneLevel = 94;
    constexpr uint8_t PhaserLevel = 95;

    // Channel Mode messages (handled across all active channels)
    constexpr uint8_t Mute = 120;
    constexpr uint8_t Reset = 121;
    constexpr uint8_t AllNotesOff = 123;
    constexpr uint8_t OmniModeOff = 124;
    constexpr uint8_t OmniModeOn = 125;
    constexpr uint8_t Monophonic = 126;
    constexpr uint8_t Polyphonic = 127;
};

// SysEx custom protocol
namespace SysEx {
    constexpr uint8_t ID = 0x7D; //Educational MIDI ID
    constexpr uint16_t Broadcast = 0x0000;
    constexpr uint16_t Server = 0x3FFF; //Server address is the MAX uint14

    // Command(System)
    constexpr uint8_t DeviceReady = 0x00;
    constexpr uint8_t ResetDeviceConfig = 0x01;
    constexpr uint8_t DiscoverDevices = 0x02;
    constexpr uint8_t Message = 0x03;
    constexpr uint8_t DeviceChanged = 0x04;
    constexpr uint8_t Error = 0x0E;

    // Command(Reserved)

    // Command(Device Configuration)
    constexpr uint8_t DeviceConstructWithDistributors = 0x20;
    constexpr uint8_t DeviceConstruct = 0x21;
    constexpr uint8_t DeviceID = 0x22;
    constexpr uint8_t DeviceName = 0x23;
    constexpr uint8_t DeviceBoolean = 0x24;
    constexpr uint8_t DeviceNumPolyphonicNotes = 0x25;

    // Command(Distributor Management)
    constexpr uint8_t GetNumOfDistributors = 0x30;
    constexpr uint8_t AddDistributor = 0x31;
    constexpr uint8_t GetAllDistributors = 0x32;
    constexpr uint8_t RemoveDistributor = 0x33;
    constexpr uint8_t RemoveAllDistributors = 0x34;
    constexpr uint8_t ToggleMuteDistributor = 0x35;

    // Command(Distributor Configuration)
    constexpr uint8_t DistributorConstruct = 0x40;
    constexpr uint8_t DistributorChannels = 0x41;
    constexpr uint8_t DistributorInstruments = 0x42;
    constexpr uint8_t DistributorMethod = 0x43;
    constexpr uint8_t DistributorBoolValues = 0x44;
    constexpr uint8_t DistributorMinMaxNotes = 0x45;

    // Command(Instrument Control)
    constexpr uint8_t ResetAllInstruments = 0x50;
    constexpr uint8_t ResetInstrument = 0x51;
    constexpr uint8_t GetInstrumentNumActiveNotes = 0x52;
    constexpr uint8_t SetInstrumentDirectMessage = 0x53;
    constexpr uint8_t SetInstrumentNoteOn = 0x54;
    constexpr uint8_t SetInstrumentNoteOff = 0x55;

    // Command(Extras)
    constexpr uint8_t ExtraStorage = 0x60;
    constexpr uint8_t ExtraLED = 0x61;
    constexpr uint8_t ExtraSD = 0x62;
    constexpr uint8_t ExtraPlayback = 0x63;
}

namespace SysExError {
    // General errors
    constexpr uint16_t UnsupportedCommand = 0x0001;
    constexpr uint16_t InvalidPayload = 0x0002;

    // Distributor errors
    constexpr uint16_t InvalidDistributor = 0x3040;

    // Extra playback errors
    constexpr uint16_t InvalidSongIndex = 0x6340;
    constexpr uint16_t SdUnavailable = 0x6341;
    constexpr uint16_t NoSong = 0x6342;
    constexpr uint16_t InvalidMidiFile = 0x6343;
    constexpr uint16_t IoError = 0x6344;
    constexpr uint16_t CapacityExceeded = 0x6345;
};

namespace MidiPlayerSubCmd {
    constexpr uint8_t Reset = 0x00, GetState = 0x01, Play = 0x02, PlaySongAt = 0x03;
    constexpr uint8_t Pause = 0x04, Stop = 0x05, Next = 0x08, Prev = 0x09;
    constexpr uint8_t Repeat = 0x0A, AutoPlay = 0x0B, Loop = 0x0C;
    constexpr uint8_t GetSongIndex = 0x10, GetSongName = 0x11;
    constexpr uint8_t GetSongDuration = 0x15, GetPosition = 0x16;
    constexpr uint8_t SetPosition = 0x17, Navigate = 0x18;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Enums
////////////////////////////////////////////////////////////////////////////////////////////////////

enum class Instrument
{ 
    None = 0,
    SW_PWM = 1,
    HW_PWM = 2,
    StepHW_PWM,
    StepSW_PWM,
    ShiftRegister,
    MultiPhase,
    StepperMotor = 0x10,
    FloppyDrive = 0x11
};

enum class Platform
{ 
    _ESP32 = 1,
    _ESP8266,
    _Teensy41,
    _ArduinoUno,
    _ArduinoMega,
    _ArduinoDue,
    _ArduinoMicro,
    _ArduinoNano
};

// Algorithmic methods to distribute notes amongst instruments
enum class DistributionMethod
{ 
    StraightThrough = 0,    // Each channel goes to the instrument with matching ID (e.g., Ch 10 -> Instrument 10)
    RoundRobin,             // Distributes notes in a circular manner
    RoundRobinBalance,      // Distributes notes in a circular manner (balances notes across instruments)
    Ascending,              // Plays note on lowest available instrument (balances notes across instruments)
    Descending,             // Plays note on highest available instrument (balances notes across instruments)
    Stack                   // TODO: Play notes polyphonically on lowest available instrument until full
};