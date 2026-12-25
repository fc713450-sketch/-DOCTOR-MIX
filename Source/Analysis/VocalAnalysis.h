#pragma once

#include "FrequencyAnalysis.h"

namespace DoctorMix
{
    class VocalAnalysis
    {
    public:
        static void evaluate (const AnalysisSnapshot& snapshot,
                              const ModeTargetProfile& profile,
                              MixDiagnosisResult& outResult);
    };
}
