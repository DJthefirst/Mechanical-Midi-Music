/*
 *-------------------------------------Mechanical-Midi-Music------------------------------------------
 *  Version: V2.1
 *  Author: DJthefirst
 *  Description: This program implements advanced MIDI control over a microcontroller-based instrument
 *----------------------------------------------------------------------------------------------------
 */

// See Device.h and the Configs folder for device setup.
// Configuration is selected in platformio.ini build_flags section.

#include <Arduino.h>
#include <memory>
#include "Networks/NetworkManager.h"
#include "Instruments/InstrumentController.h"
#include "MsgHandling/MessageRouter.h"
#include "Distributors/DistributorManager.h"
#include "MsgHandling/SysExMsgHandler.h"
#include "MsgHandling/MidiMsgHandler.h"
#include "Extras/Extras.h"
#include "Utility/StartupSound.h"

// Include the selected instrument type.
#define STRINGIFY(x) #x
#define INCLUDE_FILE(x) STRINGIFY(x)
  #include CFG_INSTRUMENT_TYPE_VALUE
#undef STRINGIFY
#undef INCLUDE_FILE

// Global components
std::shared_ptr<InstrumentControllerBase> instrumentController;
std::shared_ptr<DistributorManager> distributorManager;
std::unique_ptr<NetworkManager> network;
std::unique_ptr<SysExMsgHandler> sysExHandler;
std::unique_ptr<MidiMsgHandler> midiMsgHandler;
std::unique_ptr<MessageRouter> messageRouter;

void setup() {

  // Initialize the Instrument Controller and Distributor Manager.
  instrumentController = InstrumentController<INSTRUMENT_TYPE>::getInstance();
  Device::InstrumentType = instrumentController->getInstrumentType();
  distributorManager = DistributorManager::getInstance(instrumentController);

  // Initialize Message Handlers for SysEx and MIDI traffic.
  sysExHandler = std::make_unique<SysExMsgHandler>(*distributorManager, *instrumentController);
  midiMsgHandler = std::make_unique<MidiMsgHandler>(*distributorManager, *sysExHandler, *instrumentController);

  // Initialize Message Router between network and MIDI/SysEx handlers.
  network = CreateNetwork();
  messageRouter = std::make_unique<MessageRouter>(*network, *midiMsgHandler, *sysExHandler, *instrumentController);

  // Broadcast Device and Distributor configuration changes to connected hosts.
  sysExHandler->setDeviceChangedCallback([]() {
    messageRouter->broadcastDeviceChanged();
  });
  distributorManager->setDeviceChangedCallback([]() {
    messageRouter->broadcastDeviceChanged();
  });


  // Begin network communication.
  network->begin();
  delay(100);

  // Initialize extras (e.g., SD MIDI player, local storage, etc.)
  Extras::init(*distributorManager, *instrumentController, *midiMsgHandler, *sysExHandler, network.get());

  // Reset all instrument outputs before starting.
  instrumentController->resetAll();

  // Play startup sound if configured.
  Utility::serviceStartupSound(*instrumentController);

  // Send Device Ready to Connect.
  MidiMessage ready(Device::GetDeviceID(), SysEx::Server, SysEx::DeviceReady, nullptr, 0);
  network->sendMessage(ready);
}

void loop() {

  // Periodically read incoming messages.
  messageRouter->processMessages();
  
  // Handle instrument timeouts and periodic updates.
  instrumentController->periodic();
  
  // Run periodic extras updates (e.g., SD MIDI playback).
  Extras::periodic();
}