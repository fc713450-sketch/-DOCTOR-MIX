#pragma once

#include <array>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    struct ModeTargetProfile
    {
        MusicMode mode = MusicMode::General;

        // Relative band energy targets vs broadband RMS (dB): [low, high]
        // Order: Sub (20-60), Bass (60-120), LowMid (120-250), Mid (250-2k), Presence (2k-6k), High (6k-20k)
        std::array<float, DSPConstants::kNumBands> bandLowDb {};
        std::array<float, DSPConstants::kNumBands> bandHighDb {};

        // Core card target windows (relative to total energy dB)
        float bassMinRelDb     = -7.0f;  // 20-120 Hz
        float bassMaxRelDb     = -2.0f;
        float midMinRelDb      = -7.0f;  // 250 Hz - 4 kHz
        float midMaxRelDb      = -1.5f;
        float highMinRelDb     = -19.0f; // 8 kHz - 20 kHz
        float highMaxRelDb     = -9.5f;

        // Dynamic & Compression targets
        float drMinDb          = 7.0f;
        float drMaxDb          = 14.0f;
        float crestMinDb       = 6.5f;
        float crestMaxDb       = 15.0f;

        // Stereo targets
        float widthMinPct      = 40.0f;
        float widthMaxPct      = 105.0f;

        // Vocal estimate targets (Mid vs Total, Mid vs Side)
        float vocalBandMinDb   = -9.5f;
        float vocalBandMaxDb   = -2.5f;
        float vocalMidRatioMin = 2.0f;
    };

    class FrequencyAnalysis
    {
    public:
        static ModeTargetProfile getProfileForMode (MusicMode mode);

        static void evaluate (const AnalysisSnapshot& snapshot,
                              const ModeTargetProfile& profile,
                              MixDiagnosisResult& outResult);
    };
}
