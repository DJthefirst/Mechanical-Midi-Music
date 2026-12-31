// NoteTables.h - Compile-time frequency calculations
#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include "Config.h"

namespace NoteTables {
    constexpr uint32_t PERIOD_FRACTION_BITS = 8;
    constexpr uint32_t PERIOD_FRACTION_SCALE = uint32_t{1} << PERIOD_FRACTION_BITS;

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    //Timer Constants
    ////////////////////////////////////////////////////////////////////////////////////////////////////

    // The frequency of notes in hz
    constexpr std::array<double, 128> noteFrequency = {
        8.175799, 8.661957, 9.177024, 9.722718, 10.300861, 10.913383, 11.562325, 12.249857, 12.978272, 13.750000, 14.567617, 15.433853, //C-1 - B-1
        16.351598, 17.323914, 18.354048, 19.445436, 20.601722, 21.826765, 23.124651, 24.499715, 25.956544, 27.500000, 29.135235, 30.867706, //C0 - B0
        32.703196, 34.647829, 36.708096, 38.890873, 41.203445, 43.653530, 46.249303, 48.999429, 51.913087, 55.000000, 58.270470, 61.735413, //C1 - B1
        65.406391, 69.295658, 73.416192, 77.781746, 82.406889, 87.307058, 92.498606, 97.998859, 103.826174, 110.000000, 116.540940, 123.470825, //C2 - B2
        130.812783, 138.591315, 146.832384, 155.563492, 164.813778, 174.614116, 184.997211, 195.997718, 207.652349, 220.000000, 233.081881, 246.941651, //C3 - B3
        261.625565, 277.182631, 293.664768, 311.127000, 329.627557, 349.228231, 369.994423, 391.995436, 415.304698, 440.000000, 466.163762, 493.883301, //C4 - B4
        523.251131, 554.365262, 587.329536, 622.254000, 659.255114, 698.456463, 739.988845, 783.990872, 830.609395, 880.000000, 932.327523, 987.766603, //C5 - B5
        1046.502261, 1108.730524, 1174.659072, 1244.507935, 1318.510228, 1396.912926, 1479.977691, 1567.981744, 1661.218790, 1760.000000, 1864.655046, 1975.533205, //C6 - B6
        2093.004522, 2217.461048, 2349.318143, 2489.015870, 2637.020455, 2793.825851, 2959.955382, 3135.963488, 3322.437581, 3520.000000, 3729.310092, 3951.066410, //C7 - B7
        4186.009045, 4434.922096, 4698.636287, 4978.031740, 5274.040911, 5587.651703, 5919.910763, 6271.926976, 6644.875161, 7040.000000, 7458.620184, 7902.132820, //C8 - B8
        8372.018090, 8869.844191, 9397.272573, 9956.063479, 10548.081821, 11175.303406, 11839.821527, 12543.853951 //C9 - G9
    };

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    // Pitch Bend Utility Functions
    ////////////////////////////////////////////////////////////////////////////////////////////////////

    // Returns the pitch bend multiplier for a given pitch bend value
    inline float pitchBendMultiplier(uint16_t pitchBend) {
        // Pitch bend range: 0x0000 to 0x3FFF (center: 0x2000)
        const float bendSemitones = (static_cast<int32_t>(pitchBend) - Midi::CTRL_CENTER)
            * static_cast<float>(CFG_PITCH_BEND_DEPTH_SEMITONES) / Midi::CTRL_CENTER;
        return std::pow(2.0f, bendSemitones / 12.0f);
    }

    // Applies pitch bend to a base frequency
    inline float applyPitchBend(float baseFrequency, uint16_t pitchBend) {
        return baseFrequency * pitchBendMultiplier(pitchBend);
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    // Q8 Period Utility Functions
    ////////////////////////////////////////////////////////////////////////////////////////////////////

    // Calculates the period in Q8 format for a given frequency, resolution, and transitions per cycle
    constexpr uint32_t periodQ8ForFrequency(double frequency, uint32_t resolutionUs, uint32_t transitionsPerCycle) {
        const double periodQ8 = 1000000.0 * PERIOD_FRACTION_SCALE / (frequency * transitionsPerCycle * resolutionUs);
        const uint32_t roundedPeriod = static_cast<uint32_t>(periodQ8 + 0.5);
        return roundedPeriod > 0 ? roundedPeriod : 1;
    }

    // Applies pitch bend to a note and returns the period in Q8 format
    inline uint32_t applyPitchBendToNoteQ8(uint8_t note, uint16_t pitchBend,
        uint32_t resolutionUs = CFG_TIMER_RESOLUTION_US, uint32_t transitionsPerCycle = 2) {
        return periodQ8ForFrequency(applyPitchBend(noteFrequency[note], pitchBend), resolutionUs, transitionsPerCycle);
    }

    // Returns the period in Q8 format for a given note and pitch bend, using a fixed number of transitions per cycle
    template<uint32_t Transitions>
    inline uint32_t notePeriodQ8(uint8_t note, uint16_t bend) {
        static constexpr auto periods = [] {
            std::array<uint32_t, 128> values{};
            for (size_t i = 0; i < values.size(); ++i) {
                values[i] = periodQ8ForFrequency(static_cast<float>(noteFrequency[i]), CFG_TIMER_RESOLUTION_US, Transitions);
            }
            return values;
        }();
        return bend == Midi::CTRL_CENTER ? periods[note] :
            applyPitchBendToNoteQ8(note, bend, CFG_TIMER_RESOLUTION_US, Transitions);
    }

    // Advances the phase accumulator by one step and returns true if the period has elapsed
    inline bool advancePeriodQ8(uint32_t periodQ8, uint32_t& phaseQ8) {
        if (periodQ8 == 0) return false;
        phaseQ8 += PERIOD_FRACTION_SCALE;
        if (phaseQ8 < periodQ8) return false;
        phaseQ8 -= periodQ8;
        return true;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    // Vibrato Utility Functions
    ////////////////////////////////////////////////////////////////////////////////////////////////////

#ifdef CFG_VIBRATO_ENABLED
    // One quarter of a sine wave, scaled to 32767. Mirror it for the other quadrants.
    inline constexpr uint16_t vibratoSine[] = {
        0,804,1608,2410,3212,4011,4808,5602,6393,7179,7962,8739,9512,10278,11039,11793,
        12539,13279,14010,14732,15446,16151,16846,17530,18204,18868,19519,20159,20787,21403,22005,22594,
        23170,23731,24279,24811,25329,25832,26319,26790,27245,27683,28105,28510,28898,29268,29621,29956,
        30273,30571,30852,31113,31356,31580,31785,31971,32137,32285,32412,32521,32609,32678,32728,32757,32767
    };

    constexpr uint32_t vibratoScale = 1u << 24;
    constexpr auto vibratoMultipliers() {
        // C++17 exp2 is not constexpr. Compute one small semitone step with exp(x)
        // and use reciprocal period ratios for equal upward and downward pitch shifts.
        constexpr double x = 0.6931471805599453 * CFG_VIBRATO_DEPTH_SEMITONES / (12.0 * 127);
        double step = 1.0;
        for (int n = 6; n > 0; --n) step = 1.0 + x * step / n;
        std::array<uint32_t, 255> ratios{};
        double ratio = 1.0;
        for (int i = 0; i <= 127; ++i) {
            ratios[127 + i] = static_cast<uint32_t>(vibratoScale / ratio + 0.5);
            ratios[127 - i] = static_cast<uint32_t>(vibratoScale * ratio + 0.5);
            ratio *= step;
        }
        return ratios;
    }

    struct VibratoChannel {
        uint16_t rateMilliHz = 5000;
        uint8_t depth = 0;

        void controlChange(uint8_t controller, uint8_t value) {
            if (value > 127) return;
            if (controller == MidiCC::ModulationWheel) depth = value;
            if (controller == MidiCC::VibratoRate) {
                rateMilliHz = value <= 64 ? (value * 5000u + 32) / 64
                                          : 5000u + ((value - 64) * 5000u + 31) / 63;
            }
        }

        uint32_t periodQ8(uint32_t base, uint32_t& phase, uint32_t elapsedMs) const {
            if (!depth || !rateMilliHz) return base;
            // MilliHertz times milliseconds gives millionths of a cycle.
            phase = (phase + static_cast<uint64_t>(rateMilliHz) * elapsedMs) % 1000000;
            const uint8_t sample = static_cast<uint8_t>((phase * 256 + 500000) / 1000000);
            const uint8_t index = sample & 63;
            const uint32_t sine = vibratoSine[(sample & 64) ? 64 - index : index];
            const int offset = (sine * depth + 16383) / 32767;
            static constexpr auto ratios = vibratoMultipliers();
            const uint32_t ratio = ratios[(sample & 128) ? 127 - offset : 127 + offset];
            const uint32_t period = (static_cast<uint64_t>(base) * ratio + vibratoScale / 2) / vibratoScale;
            return period ? period : 1;
        }
    };
#endif
}