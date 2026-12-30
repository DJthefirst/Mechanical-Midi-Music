#include "Extras.h"
#include "Config.h"
#include "Instruments/InstrumentControllerBase.h"

#ifdef CFG_EXTRA_ADDRESSABLE_LEDS
#include "AddrLED.h"
#endif

#ifdef CFG_EXTRA_LOCAL_STORAGE
#include "LocalStorage/LocalStorageFactory.h"
#endif

#ifdef CFG_EXTRA_SD_MIDI_PLAYER
#include "SdMidiPlayer.h"
#include "Device.h"
#include "MsgHandling/MidiMsgHandler.h"
#include "MsgHandling/SysExError.h"
#include "MsgHandling/SysExMsgHandler.h"
#include "Networks/NetworkManager.h"
#include <memory>

namespace {
    InstrumentControllerBase* playbackController;
    MidiMsgHandler* playbackMidiHandler;
    NetworkManager* playbackNetwork;
    std::unique_ptr<SdMidiPlayer> sdMidiPlayer;
}
#endif

void Extras::init([[maybe_unused]] DistributorManager& distributorManager,
                  InstrumentControllerBase& instrumentController,
                  [[maybe_unused]] MidiMsgHandler& midiMsgHandler,
                  [[maybe_unused]] SysExMsgHandler& sysExHandler,
                  [[maybe_unused]] NetworkManager* network) {
                   
// Initialize Local Storage if the feature is enabled.
#ifdef CFG_EXTRA_LOCAL_STORAGE
    LocalStorageFactory::getInstance().initializeDeviceConfiguration(distributorManager);
#endif

// Initialize the SD MIDI player if the feature is enabled.
#ifdef CFG_EXTRA_SD_MIDI_PLAYER
    playbackController = &instrumentController;
    playbackMidiHandler = &midiMsgHandler;
    playbackNetwork = network;
    sdMidiPlayer = std::make_unique<SdMidiPlayer>(

        // Callback for handling outgoing MIDI messages.
        [](const MidiMessage& message) {
            if (auto response = playbackMidiHandler->processMessage(message); response && playbackNetwork) {
                playbackNetwork->sendMessage(*response);
            }
        },

        // Callback for stopping all playback.
        []() { playbackController->stopAll(); },
        
        // Callback for playback errors.
        [](uint16_t error) {
            if (playbackNetwork) {
                playbackNetwork->sendMessage(SysExError::makeMessage(Device::GetDeviceID(), SysEx::Server,
                    SysEx::ExtraPlayback, error));
            }
        }, millis);

    sysExHandler.setSdMidiPlayer(*sdMidiPlayer);
    sdMidiPlayer->begin();
#endif

}

void Extras::periodic() {

#ifdef CFG_EXTRA_SD_MIDI_PLAYER
    if (sdMidiPlayer) sdMidiPlayer->update(millis());
#endif

#ifdef CFG_EXTRA_ADDRESSABLE_LEDS
    AddrLED::get().periodic();
#endif
}
