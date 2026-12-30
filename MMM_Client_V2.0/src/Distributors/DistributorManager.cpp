/*
 * DistributorManager.cpp
 *
 * Manages the collection of distributors and their operations.
 * Extracted from the original MessageHandler to follow single responsibility principle.
 */

#include "DistributorManager.h"
#include "../Instruments/InstrumentControllerBase.h"
#include <Arduino.h>
#include <algorithm>

// Private constructor
DistributorManager::DistributorManager(std::shared_ptr<InstrumentControllerBase> instrumentController)
    : m_ptrInstrumentController(instrumentController) {
    
// Initialize startup distributors if configured and local storage is not used.
#if defined(CFG_STARTUP_DISTRIBUTORS) && !defined(CFG_EXTRA_LOCAL_STORAGE)
    constexpr struct {
        uint16_t channels;
        uint32_t instruments;
        DistributionMethod method;
    } defaults[] = {CFG_STARTUP_DISTRIBUTORS};
    static_assert(sizeof(defaults) / sizeof(defaults[0]) <= MAX_DISTRIBUTORS,
                  "Too many startup distributors");

    for (const auto& config : defaults) {
        auto distributor = std::make_unique<Distributor>(m_ptrInstrumentController);
        distributor->setChannels(config.channels);
        distributor->setInstruments(config.instruments);
        distributor->setDistributionMethod(config.method);
        m_distributors.push_back(std::move(distributor));
    }
#endif
}

// Singleton instance getter
std::shared_ptr<DistributorManager> DistributorManager::getInstance(std::shared_ptr<InstrumentControllerBase> instrumentController) {
    static std::shared_ptr<DistributorManager> instance = nullptr;
    if (!instance) {
        if (!instrumentController) {
            // Error: First call must provide instrumentController
            return nullptr;
        }
        instance = std::shared_ptr<DistributorManager>(new DistributorManager(instrumentController));
    }
    return instance;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Distributor Management
////////////////////////////////////////////////////////////////////////////////////////////////////

// Create a default Distributor and add it to the Distribution Pool
void DistributorManager::addDistributor()
{
    if (m_distributors.size() >= MAX_DISTRIBUTORS) return;
    m_distributors.push_back(std::make_unique<Distributor>(m_ptrInstrumentController));
    localStorageAddDistributor();
    broadcastDistributorChanged();
}

// Create a Distributor from a Construct and add it to the Distribution Pool
bool DistributorManager::addDistributor(const uint8_t data[], size_t length)
{
    if (data == nullptr || length < DISTRIBUTOR_NUM_CFG_BYTES || m_distributors.size() >= MAX_DISTRIBUTORS) {
        return false;
    }
    m_distributors.push_back(std::make_unique<Distributor>(m_ptrInstrumentController));
    m_distributors.back()->setDistributor(data);
    localStorageAddDistributor();
    broadcastDistributorChanged();
    return true;
}

// Updates the designated Distributor in the Distribution Pool
// from a construct or adds a new Distributor
bool DistributorManager::setDistributor(const uint8_t data[], size_t length)
{
    if (data == nullptr || length < DISTRIBUTOR_NUM_CFG_BYTES) return false;

    // Decode distributor ID from the first two bytes
    uint16_t distributorID = (static_cast<uint16_t>(data[0]) << 7) | static_cast<uint16_t>(data[1]);
    if (distributorID >= MAX_DISTRIBUTORS) return false;
    
    // If distributor ID is beyond current range, add new distributors
    while (distributorID >= m_distributors.size()) {
        addDistributor();
    }
    
    // Update the specified distributor
    m_distributors[distributorID]->setDistributor(data);
    localStorageUpdateDistributor(distributorID, data);
    broadcastDistributorChanged();
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Message Processing
////////////////////////////////////////////////////////////////////////////////////////////////////

// Send message to all distributors which accept the designated message's channel.
void DistributorManager::distributeMessage(const MidiMessage& message)
{
    // In omni mode every distributor listens on all channels
    const uint8_t channel = message.channel();
    for (const auto& distributor : m_distributors) {
        if (Device::OmniMode || distributor->getChannels()[channel]) {
            distributor->processMessage(message);
        }
    }
}



// Removes the designated Distributor from the Distribution Pool
void DistributorManager::removeDistributor(uint16_t id)
{
    if (id >= m_distributors.size()) return;
    m_distributors.erase(m_distributors.begin() + id);
    localStorageRemoveDistributor(id);
    broadcastDistributorChanged();
}

// Clear Distribution Pool
void DistributorManager::removeAllDistributors()
{
    m_ptrInstrumentController->stopAll(); // Safety Stops all Playing Notes
    m_distributors.clear();
    localStorageClearDistributors();
    broadcastDistributorChanged();
}

// Returns the indexed Distributor from the Distribution Pool
Distributor& DistributorManager::getDistributor(uint16_t index)
{
    if (m_distributors.empty()) {
        m_distributors.push_back(std::make_unique<Distributor>(m_ptrInstrumentController));
    }

    if (index >= m_distributors.size()) index = static_cast<uint16_t>(m_distributors.size() - 1);
    return *m_distributors[index];
}

// Returns indexed Distributor Construct
std::array<uint8_t, DISTRIBUTOR_NUM_CFG_BYTES> DistributorManager::getDistributorSerial(uint16_t index)
{
    if (m_distributors.empty()) {
        return {};
    }

    if (index >= m_distributors.size()) return {};

    // Append Distributor ID to the Construct
    auto distributorObj = m_distributors[index]->toSerial();
    distributorObj[0] = static_cast<uint8_t>((index >> 7) & 0x7F);
    distributorObj[1] = static_cast<uint8_t>((index >> 0) & 0x7F);
    return distributorObj;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Distributor Query Helpers
////////////////////////////////////////////////////////////////////////////////////////////////////

std::bitset<NUM_Channels> DistributorManager::getDistributorChannels(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        return m_distributors[distributorId]->getChannels();
    }
    return 0;
}

std::bitset<NUM_Instruments> DistributorManager::getDistributorInstruments(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        return m_distributors[distributorId]->getInstruments();
    }
    return 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Local Storage Implementation
////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef CFG_EXTRA_LOCAL_STORAGE

void DistributorManager::localStorageAddDistributor()
{
    uint8_t distIndex = m_distributors.size() - 1;
    LocalStorageFactory::getInstance().setDistributorConstruct(distIndex, getDistributorSerial(distIndex).data());
    LocalStorageFactory::getInstance().setNumOfDistributors(m_distributors.size());
}

void DistributorManager::localStorageRemoveDistributor(uint16_t id)
{
    LocalStorageFactory::getInstance().setNumOfDistributors(m_distributors.size());

    for (size_t i = id; i < m_distributors.size(); i++) {
        LocalStorageFactory::getInstance().setDistributorConstruct(i, getDistributorSerial(i).data());
    }
}

void DistributorManager::localStorageUpdateDistributor(uint16_t distributorID, const uint8_t* data)
{
    LocalStorageFactory::getInstance().setDistributorConstruct(distributorID, data);
}

void DistributorManager::localStorageClearDistributors()
{
    LocalStorageFactory::getInstance().setNumOfDistributors(m_distributors.size());
}

#endif

////////////////////////////////////////////////////////////////////////////////////////////////////
// Distributor Configuration Helpers
////////////////////////////////////////////////////////////////////////////////////////////////////

void DistributorManager::setDistributorChannels(uint16_t distributorId, std::bitset<NUM_Channels> channels)
{
    if (distributorId < m_distributors.size()) {
        m_distributors[distributorId]->setChannels(channels);
        localStorageUpdateDistributor(distributorId, getDistributorSerial(distributorId).data());
        broadcastDistributorChanged();
    }
}

void DistributorManager::setDistributorInstruments(uint16_t distributorId, std::bitset<NUM_Instruments> instruments)
{
    if (distributorId < m_distributors.size()) {
        m_distributors[distributorId]->setInstruments(instruments);
        localStorageUpdateDistributor(distributorId, getDistributorSerial(distributorId).data());
        broadcastDistributorChanged();
    }
}

void DistributorManager::setDistributorMethod(uint16_t distributorId, DistributionMethod method)
{
    if (distributorId < m_distributors.size()) {
        m_distributors[distributorId]->setDistributionMethod(method);
        localStorageUpdateDistributor(distributorId, getDistributorSerial(distributorId).data());
        broadcastDistributorChanged();
    }
}

void DistributorManager::setDistributorBoolValues(uint16_t distributorId, uint16_t boolValues)
{
    if (distributorId < m_distributors.size()) {
        m_distributors[distributorId]->setDistributorBoolValues(boolValues);
        localStorageUpdateDistributor(distributorId, getDistributorSerial(distributorId).data());
        broadcastDistributorChanged();
    }
}

void DistributorManager::setDistributorMinMaxNotes(uint16_t distributorId, uint8_t minNote, uint8_t maxNote)
{
    if (distributorId < m_distributors.size()) {
        m_distributors[distributorId]->setMinMaxNote(minNote, maxNote);
        localStorageUpdateDistributor(distributorId, getDistributorSerial(distributorId).data());
        broadcastDistributorChanged();
    }
}

void DistributorManager::toggleDistributorMute(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        m_distributors[distributorId]->toggleMuted();
        localStorageUpdateDistributor(distributorId, getDistributorSerial(distributorId).data());
        m_ptrInstrumentController->stopAll();
        broadcastDistributorChanged();
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// Additional Getter Methods
////////////////////////////////////////////////////////////////////////////////////////////////////

DistributionMethod DistributorManager::getDistributorMethod(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        return m_distributors[distributorId]->getDistributionMethod();
    }
    return DistributionMethod::RoundRobinBalance; // Default fallback
}

uint16_t DistributorManager::getDistributorBoolValues(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        return m_distributors[distributorId]->getDistributorBoolValues();
    }
    return 0;
}

uint8_t DistributorManager::getDistributorMinNote(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        return m_distributors[distributorId]->getMinNote();
    }
    return 0;
}

uint8_t DistributorManager::getDistributorMaxNote(uint16_t distributorId)
{
    if (distributorId < m_distributors.size()) {
        return m_distributors[distributorId]->getMaxNote();
    }
    return 127;
}
