#include <unity.h>
#include "Distributors/Distributor.h"
#include "Instruments/InstrumentControllerBase.h"

Distributor::Distributor(std::shared_ptr<InstrumentControllerBase>) {}
Distributor::~Distributor() = default;

namespace {
class TestInstrument : public InstrumentControllerBase {
public:
    void reset(uint8_t) override { stopAll(); }
    void resetAll() override { stopAll(); }
    void playNote(uint8_t, uint8_t note, uint8_t, uint8_t) override { activeNote = note; }
    void stopNote(uint8_t, uint8_t, uint8_t velocity, uint8_t) override {
        releaseVelocity = velocity;
        stopAll();
    }
    void stopAll() override { activeNote = NONE; }
    uint8_t getNumActiveNotes(uint8_t) override { return activeNote != NONE; }
    bool isNoteActive(uint8_t instrument, uint8_t note) override {
        return instrument == 0 && note <= 127 && activeNote == note;
    }

    uint8_t releaseVelocity = 0;

private:
    uint8_t activeNote = NONE;
};
}

void setUp() {}
void tearDown() {}

void test_routed_note_off_only_stops_the_matching_note() {
    Distributor first(nullptr);
    Distributor second(nullptr);
    TestInstrument instrument;
    InstrumentControllerBase& controller = instrument;
    controller.playNote(0, 60, 100, 2, &first);

    TEST_ASSERT_FALSE(controller.stopNote(0, 60, 30, 2, &second));
    TEST_ASSERT_FALSE(controller.stopNote(0, 60, 30, 3, &first));
    TEST_ASSERT_FALSE(controller.stopNote(0, 61, 30, 2, &first));
    TEST_ASSERT_TRUE(controller.isNoteActive(0, 60));

    TEST_ASSERT_TRUE(controller.stopNote(0, 60, 30, 2, &first));
    TEST_ASSERT_FALSE(controller.isNoteActive(0, 60));
    TEST_ASSERT_EQUAL_UINT8(30, instrument.releaseVelocity);
    TEST_ASSERT_FALSE(controller.stopNote(0, 60, 30, 2, &first));
}

int main() {
    UNITY_BEGIN();
    RUN_TEST(test_routed_note_off_only_stops_the_matching_note);
    return UNITY_END();
}
