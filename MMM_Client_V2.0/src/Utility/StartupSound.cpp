#include "StartupSound.h"
#include "Config.h"

#ifdef CFG_STARTUP_SOUND_NOTES
#include "Instruments/InstrumentControllerBase.h"
#endif

void Utility::serviceStartupSound([[maybe_unused]] InstrumentControllerBase& instrumentController) {
#ifdef CFG_STARTUP_SOUND_NOTES

    // Prepare the array of startup notes from the configuration.
    static constexpr uint8_t startupNotes[] = {CFG_STARTUP_SOUND_NOTES};
    static_assert([] {
        for (const auto note : startupNotes) {
            if (note < CFG_MIN_NOTE || note > CFG_MAX_NOTE) return false;
        }
        return true;
    }(), "Startup sound notes must be within the configured instrument range");

    // Iterate through each startup note and play it sequentially.
    constexpr uint32_t noteIntervalMs = 1000;
    for (const auto note : startupNotes) {
        const uint32_t startedAt = millis();

        // Play the note on all instrument outputs.
        for (uint8_t output = 0; output < HardwareConfig::MAX_NUM_INSTRUMENTS; ++output) {
            instrumentController.playNote(output, note, 64, 0, nullptr);
        }

        // Keep controller protections running while setup waits for the note to finish.
        while (static_cast<uint32_t>(millis() - startedAt) < noteIntervalMs) {
            instrumentController.periodic();
            yield();
        }

        // Stop all notes before moving to the next one.
        instrumentController.stopAll();
    }

    // Reset all instrument outputs after the startup sound sequence.
    instrumentController.resetAll();

#endif
}
