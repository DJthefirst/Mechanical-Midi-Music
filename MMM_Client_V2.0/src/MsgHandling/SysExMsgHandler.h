/*
 * SysExMsgHandler.h
 * 
 * Handles SysEx MIDI messages for device configuration and management.
 * Extracted from the original MessageHandler to follow single responsibility principle.
 */

#pragma once

#include "Device.h" 
#include "MidiMessage.h"
#include "Constants.h"

#ifdef CFG_EXTRA_LOCAL_STORAGE
    #include "Extras/LocalStorage/LocalStorageFactory.h"
#endif

#include <array>
#include <cstdint>
#include <optional>

// Forward declaration
class DistributorManager;
class InstrumentControllerBase;
class SdMidiPlayer;

class SysExMsgHandler {
public:
    // A plain function pointer is all a capture-less callback needs and is lighter than std::function
    using DeviceChangedCallback = void (*)();

private:
    DistributorManager* m_distributorManager;
    InstrumentControllerBase* m_instrumentController;

    uint16_t m_sourceId = Device::GetDeviceID();
    uint16_t m_destinationId = 0;
    
    // Callback for when device configuration changes
    DeviceChangedCallback m_deviceChangedCallback = nullptr;
#ifdef CFG_EXTRA_SD_MIDI_PLAYER
    SdMidiPlayer* m_sdMidiPlayer = nullptr;
#endif

public:

    explicit SysExMsgHandler(DistributorManager& distributorManager, InstrumentControllerBase& instrumentController);

    std::optional<MidiMessage> processSysExMessage(const MidiMessage& message);
    
    void setDeviceChangedCallback(DeviceChangedCallback callback);
#ifdef CFG_EXTRA_SD_MIDI_PLAYER
    void setSdMidiPlayer(SdMidiPlayer& player) { m_sdMidiPlayer = &player; }
#endif

private:
    bool handleDeviceCommand(const MidiMessage& message, std::optional<MidiMessage>& response);
    bool handleDistributorCommand(const MidiMessage& message, std::optional<MidiMessage>& response);
    bool handleInstrumentCommand(const MidiMessage& message, std::optional<MidiMessage>& response);

    // Device configuration commands
    MidiMessage sysExDeviceReady(const MidiMessage& message);
    void sysExResetDeviceConfig(const MidiMessage& message);
    MidiMessage sysExDiscoverDevices(const MidiMessage& message);
    
    MidiMessage sysExGetDeviceConstructWithDistributors(const MidiMessage& message);
    MidiMessage sysExGetDeviceConstruct(const MidiMessage& message);
    MidiMessage sysExGetDeviceID(const MidiMessage& message);
    MidiMessage sysExGetDeviceName(const MidiMessage& message);
    MidiMessage sysExGetDeviceBoolean(const MidiMessage& message);
    
    void sysExSetDeviceConstructWithDistributors(const MidiMessage& message);
    void sysExSetDeviceConstruct(const MidiMessage& message);
    void sysExSetDeviceID(const MidiMessage& message);
    void sysExSetDeviceName(const MidiMessage& message);
    void sysExSetDeviceBoolean(const MidiMessage& message);
    
    // Distributor management commands (delegates to DistributorManager)
    MidiMessage sysExGetNumOfDistributors(const MidiMessage& message);
    MidiMessage sysExGetAllDistributors(const MidiMessage& message);
    MidiMessage sysExToggleMuteDistributor(const MidiMessage& message);
    
    MidiMessage sysExGetDistributorConstruct(const MidiMessage& message);
    MidiMessage sysExGetDistributorChannels(const MidiMessage& message);
    MidiMessage sysExGetDistributorInstruments(const MidiMessage& message);
    MidiMessage sysExGetDistributorMethod(const MidiMessage& message);
    MidiMessage sysExGetDistributorBoolValues(const MidiMessage& message);
    MidiMessage sysExGetDistributorMinMaxNotes(const MidiMessage& message);
    MidiMessage sysExGetDistributorNumPolyphonicNotes(const MidiMessage& message);
    
    bool sysExSetDistributor(const MidiMessage& message);
    void sysExSetDistributorChannels(const MidiMessage& message);
    void sysExSetDistributorInstruments(const MidiMessage& message);
    void sysExSetDistributorMethod(const MidiMessage& message);
    void sysExSetDistributorBoolValues(const MidiMessage& message);
    void sysExSetDistributorMinMaxNotes(const MidiMessage& message);
    void sysExSetDistributorNumPolyphonicNotes(const MidiMessage& message);

    void sysExResetAllInstruments(const MidiMessage& message);
    void sysExResetInstrument(const MidiMessage& message);
    MidiMessage sysExGetInstrumentNumActiveNotes(const MidiMessage& message);
    void sysExSetInstrumentNoteOn(const MidiMessage& message);
    void sysExSetInstrumentNoteOff(const MidiMessage& message);
    
    // Helper methods
    void broadcastDeviceChanged();
    bool isValidDestination(const MidiMessage& message) const;
    MidiMessage commandError(const MidiMessage& request, uint16_t errorCode) const;
    MidiMessage unsupportedCommand(const MidiMessage& request) const;
    
    // Local Storage helpers
    #ifdef CFG_EXTRA_LOCAL_STORAGE
        void localStorageSetDeviceName(char* name);
        void localStorageAddDistributor();
        void localStorageRemoveDistributor(uint8_t id);
        void localStorageUpdateDistributor(uint16_t distributorID, const uint8_t* data);
        void localStorageClearDistributors();
        void localStorageReset();
    #else
        void localStorageSetDeviceName(char* name) {}
        void localStorageAddDistributor() {}
        void localStorageRemoveDistributor(uint8_t id) {}
        void localStorageUpdateDistributor(uint16_t distributorID, const uint8_t* data) {}
        void localStorageClearDistributors() {}
        void localStorageReset() {}
    #endif
};