#pragma once

#include "FrequencyAnalysis.h"

namespace DoctorMix
{
    class RecommendationEngine
    {
    public:
        static void populate (const AnalysisSnapshot& snapshot,
                              const ModeTargetProfile& profile,
                              MixDiagnosisResult& ioResult);
    };
}
