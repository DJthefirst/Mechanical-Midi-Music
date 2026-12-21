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

    inline float pitchBendMultiplier(uint16_t pitchBend) {
        // Pitch bend range: 0x0000 to 0x3FFF (center: 0x2000)
        // ±2 semitones range
        float bendSemitones = ((int16_t)pitchBend - 0x2000) * 2.0f / 0x2000;
        return std::pow(2.0f, bendSemitones / 12.0f);
    }

    inline float applyPitchBend(float baseFrequency, uint16_t pitchBend) {
        return baseFrequency * pitchBendMultiplier(pitchBend);
    }

    inline uint32_t applyPitchBendToNoteQ8(uint8_t note, uint16_t pitchBend,
                                           uint32_t resolutionUs = CFG_TIMER_RESOLUTION_US,
                                           uint32_t transitionsPerCycle = 2) {
        const double frequency = static_cast<double>(applyPitchBend(noteFrequency[note], pitchBend));
        const double periodQ8 = 1000000.0 * PERIOD_FRACTION_SCALE /
            (frequency * transitionsPerCycle * resolutionUs);
        const uint32_t roundedPeriod = static_cast<uint32_t>(periodQ8 + 0.5);
        return roundedPeriod > 0 ? roundedPeriod : 1;
    }

    inline bool advancePeriodQ8(uint32_t periodQ8, uint32_t& phaseQ8) {
        if (periodQ8 == 0) return false;
        phaseQ8 += PERIOD_FRACTION_SCALE;
        if (phaseQ8 < periodQ8) return false;
        phaseQ8 -= periodQ8;
        return true;
    }
    
    // Note validation
    constexpr bool isValidNote(uint8_t note) {
        return note < 128;
    }
    
    // Note range limiting
    constexpr uint8_t clampNote(uint8_t note, uint8_t minNote, uint8_t maxNote) {
        if (note < minNote) return minNote;
        if (note > maxNote) return maxNote;
        return note;
    }

    ////////////////////////////////////////////////////////////////////////////////////////////////////
    // Vibrato Utility Functions
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    
    // Update vibrato phase counter (call periodically during tick)
    // Returns new phase value after increment and wrap-around
    inline uint16_t updateVibratoPhase(uint16_t currentPhase, uint8_t rate) {
        currentPhase += rate;
        if (currentPhase >= 36000) {
            currentPhase -= 36000;
        }
        return currentPhase;
    }
    
    // Calculate vibrato offset using optimized triangle wave
    // phase: 0-35999 (full cycle)
    // depth: 0-127 (modulation wheel value)
    // Returns: offset value to apply to period
    inline int16_t calculateVibratoOffset(uint16_t phase, uint8_t depth) {
        if (depth == 0) return 0;
        
        int16_t vibratoOffset;
        
        // Optimized triangle wave using bit shifts where possible
        if (phase < 18000) {
            // Rising from -127 to +127
            vibratoOffset = ((int32_t)phase * 254 / 18000) - 127;
        } else {
            // Falling from +127 to -127  
            vibratoOffset = 127 - ((int32_t)(phase - 18000) * 254 / 18000);
        }
        
        // Apply depth scaling using bit shift (>> 7 is divide by 128)
        vibratoOffset = (vibratoOffset * depth) >> 7;
        
        return vibratoOffset;
    }
    
    inline uint32_t applyVibratoToPeriodQ8(uint32_t activePeriodQ8, int16_t vibratoOffset) {
        const int64_t adjustment =
            (static_cast<int64_t>(activePeriodQ8) * vibratoOffset) >> 10;
        int64_t targetPeriod = static_cast<int64_t>(activePeriodQ8) - adjustment;
        const int64_t minimumPeriod = 10 * PERIOD_FRACTION_SCALE;
        const int64_t maximumPeriod = 65000 * PERIOD_FRACTION_SCALE;
        if (targetPeriod < minimumPeriod) targetPeriod = minimumPeriod;
        if (targetPeriod > maximumPeriod) targetPeriod = maximumPeriod;
        return static_cast<uint32_t>(targetPeriod);
    }
}