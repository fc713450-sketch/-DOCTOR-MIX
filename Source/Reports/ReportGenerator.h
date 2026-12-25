#pragma once

#include <juce_core/juce_core.h>
#include <string>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    /**
     * Generates structured text and self-contained vector PDF 1.4 reports
     * with zero external dependencies (works identically on Windows, macOS, Linux).
     */
    class ReportGenerator
    {
    public:
        static std::string buildPlainTextReport (const AnalysisSnapshot& snapshot,
                                                 const MixDiagnosisResult& diagnosis);

        static bool exportToPdf (const juce::File& targetFile,
                                 const AnalysisSnapshot& snapshot,
                                 const MixDiagnosisResult& diagnosis,
                                 std::string& outError);

        static bool exportToText (const juce::File& targetFile,
                                  const AnalysisSnapshot& snapshot,
                                  const MixDiagnosisResult& diagnosis,
                                  std::string& outError);
    };
}
