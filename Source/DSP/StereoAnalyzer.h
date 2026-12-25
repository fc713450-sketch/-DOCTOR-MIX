#pragma once

#include <array>
#include <cstdint>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class StereoAnalyzer
    {
    public:
        void prepare (double sampleRate);
        void resetSession();
        void resetAll();

        void pushSample (float left, float right, bool recordSession);
        void fillSnapshot (AnalysisSnapshot& snapshot) const;

        float getLiveCorrelation() const noexcept { return liveCorrelation; }

    private:
        static float powerToDb (double p) noexcept;

        double sampleRate = DSPConstants::kDefaultSampleRate;

        // Live rolling correlation (~200 ms EMA)
        double liveAlpha = 0.0005;
        double liveLR = 0.0;
        double liveLL = 0.0;
        double liveRR = 0.0;
        float  liveCorrelation = 1.0f;

        // Session accumulators
        double sessLR = 0.0;
        double sessLL = 0.0;
        double sessRR = 0.0;
        double sessMM = 0.0;
        double sessSS = 0.0;
        uint64_t sessSamples = 0;

        // Short-window correlation tracking (~250 ms) for minCorrelation & phase risk %
        int winSize = 11025;
        int winCounter = 0;
        double winLR = 0.0;
        double winLL = 0.0;
        double winRR = 0.0;
        float  minCorr = 1.0f;
        uint64_t totalCorrWindows = 0;
        uint64_t negativeCorrWindows = 0;

        // Vectorscope decimated buffer
        std::array<float, DSPConstants::kVectorscopePoints> scopeL {};
        std::array<float, DSPConstants::kVectorscopePoints> scopeR {};
        int scopeWriteIdx = 0;
        int scopeDecim = 0;
        int scopeDecimFactor = 8;
        int scopeValidCount = 0;
    };
}
