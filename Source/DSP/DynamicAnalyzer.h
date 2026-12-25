#pragma once

#include <array>
#include <vector>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class DynamicAnalyzer
    {
    public:
        void prepare (double sampleRate);
        void resetSession();
        void resetAll();

        void pushSample (float left, float right, bool recordSession);
        void fillSnapshot (AnalysisSnapshot& snapshot) const;

    private:
        double sampleRate = DSPConstants::kDefaultSampleRate;

        // 400 ms analysis window for short-term RMS & crest history
        int windowSamples = 17640;
        int windowCount   = 0;
        double winSumSq   = 0.0;
        float  winPeak    = 0.0f;

        std::vector<float> activeWindowRmsDb;
        float momentaryMaxRmsDb = -120.0f;
        float quietestActiveRmsDb = 0.0f;

        std::array<float, DSPConstants::kHistoryPoints> rmsHistoryDb {};
        std::array<float, DSPConstants::kHistoryPoints> crestHistoryDb {};
        int historyWriteIdx = 0;
        int historyCount    = 0;
    };
}
