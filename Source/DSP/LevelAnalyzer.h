#pragma once

#include <cstdint>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class LevelAnalyzer
    {
    public:
        void prepare (double sampleRate);
        void resetSession();
        void resetAll();

        void pushSample (float left, float right, bool recordSession);
        void fillSnapshot (AnalysisSnapshot& snapshot) const;

        float getLivePeakLeftDb()  const noexcept;
        float getLivePeakRightDb() const noexcept;
        float getLiveRmsLeftDb()   const noexcept;
        float getLiveRmsRightDb()  const noexcept;

    private:
        struct Biquad
        {
            double b0 = 1.0, b1 = 0.0, b2 = 0.0;
            double a1 = 0.0, a2 = 0.0;
            double z1 = 0.0, z2 = 0.0;

            void reset() noexcept { z1 = z2 = 0.0; }
            double process (double x) noexcept
            {
                const double y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b2 * x - a2 * y;
                return y;
            }
        };

        void updateKWeightingCoefficients (double sr);
        static float cubicHermite4xMax (float y0, float y1, float y2, float y3) noexcept;
        static float ampToDb (double amp) noexcept;
        static float powerToDb (double p) noexcept;

        double sampleRate = DSPConstants::kDefaultSampleRate;

        // Live meter state (fast attack, smooth exponential decay)
        float livePeakL = 0.0f;
        float livePeakR = 0.0f;
        double liveRmsSqL = 0.0;
        double liveRmsSqR = 0.0;
        double liveRmsAlpha = 0.001;
        double livePeakDecay = 0.9997;

        // 4-sample history for cubic Hermite 4x true-peak interpolation
        float histL[4] {};
        float histR[4] {};

        // Session accumulators
        double sessionSumSqL = 0.0;
        double sessionSumSqR = 0.0;
        double sessionSumSqK = 0.0; // K-weighted combined energy
        uint64_t sessionSampleCount = 0;
        float sessionPeakL = 0.0f;
        float sessionPeakR = 0.0f;
        float sessionTruePeak = 0.0f;
        uint64_t clippedSamples = 0;

        // BS.1770 K-weighting filters (Stage 1 high shelf + Stage 2 RLB high pass)
        Biquad kStage1L, kStage1R;
        Biquad kStage2L, kStage2R;
    };
}
