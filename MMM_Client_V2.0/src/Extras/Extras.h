#pragma once

class DistributorManager;
class InstrumentControllerBase;
class MidiMsgHandler;
class NetworkManager;
class SysExMsgHandler;

namespace Extras {
    void init(DistributorManager& distributorManager, InstrumentControllerBase& instrumentController,
              MidiMsgHandler& midiMsgHandler, SysExMsgHandler& sysExHandler, NetworkManager* network);
    void periodic();
}
