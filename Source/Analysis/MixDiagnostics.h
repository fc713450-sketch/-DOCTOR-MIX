#pragma once

#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class MixDiagnostics
    {
    public:
        static MixDiagnosisResult analyze (const AnalysisSnapshot& snapshot, MusicMode mode);
    };
}
