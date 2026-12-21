#pragma once
// Only include network headers if their macros are defined
#ifdef CFG_MMM_NETWORK_SERIAL
#include "Networks/NetworkSerial.h"
#endif
#ifdef CFG_MMM_NETWORK_USB
#include "Networks/NetworkUSB/NetworkUSB.h"
#endif
#ifdef CFG_MMM_NETWORK_DIN
#include "Networks/NetworkDIN.h"
#endif
#ifdef CFG_MMM_NETWORK_UDP
#include "Networks/NetworkUDP/NetworkUDP.h"
#endif

#include "INetwork.h"
#include <vector>
#include <memory>

// Dynamic MultiNetwork backed by a vector. The factory can push_back compiled-in
// networks without needing combinatorial preprocessor defines.
class NetworkManager : public INetwork {
private:
    std::vector<std::unique_ptr<INetwork>> m_networks;

public:
    NetworkManager() = default;

    template<typename NetT, typename... Args>
    void addNetwork(Args&&... args) {
        m_networks.push_back(std::make_unique<NetT>(std::forward<Args>(args)...));
    }

    void begin() override {
        for (auto& net : m_networks) if (net) net->begin();
    }
    size_t numberOfNetworks() const {
        return m_networks.size();
    }

    // Get individual network for direct access
    INetwork* getNetwork(size_t index) {
        if (index < m_networks.size()) {
            return m_networks[index].get();
        }
        return nullptr;
    }

    // Send message to all networks
    void sendMessage(const MidiMessage& message) override {
        for (auto& net : m_networks) if (net) net->sendMessage(message);
    }

    // Send message to all networks except the specified one
    void sendMessageToOthers(const MidiMessage& message, const INetwork* excludeNetwork) {
        for (auto& net : m_networks) {
            if (net && net.get() != excludeNetwork) {
                net->sendMessage(message);
            }
        }
    }

    // Send message to a specific network
    void sendMessageToNetwork(const MidiMessage& message, INetwork* targetNetwork) {
        if (targetNetwork) {
            targetNetwork->sendMessage(message);
        }
    }

    void sendString(const String& message) override {
        for (auto& net : m_networks) if (net) net->sendString(message);
    }

    std::optional<MidiMessage> readMessage() override {
        for (auto& net : m_networks) {
            if (!net) continue;
            auto msg = net->readMessage();
            if (msg.has_value()) return msg;
        }
        return std::nullopt;
    }
};

// Factory: create a MultiNetwork and push compiled-in network instances into it.
inline std::unique_ptr<NetworkManager> CreateNetwork(){
    auto net = std::make_unique<NetworkManager>();

#ifdef CFG_MMM_NETWORK_SERIAL
    net->addNetwork<NetworkSerial>();
#endif
#ifdef NetworkUSB
    net->addNetwork<NetworkUSB>();
#endif
#ifdef CFG_MMM_NETWORK_DIN
    net->addNetwork<NetworkDIN>();
#endif
#ifdef CFG_MMM_NETWORK_UDP
    net->addNetwork<NetworkUDP>();
#endif
    if(net->numberOfNetworks() == 0){
        // No networks compiled in - handle error as appropriate
        // For now, we just return an empty MultiNetwork
    }

    return net;
}