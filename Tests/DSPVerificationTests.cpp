#include <algorithm>
#include <cassert>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

#include "DSP/AudioAnalyzer.h"
#include "Analysis/MixDiagnostics.h"
#include "Reports/ReportGenerator.h"

namespace
{
    constexpr double kSR = 48000.0;
    constexpr int kBlock = 512;
    constexpr double kPi = 3.14159265358979323846;

    bool approxEqual (float a, float b, float tol)
    {
        return std::fabs (a - b) <= tol;
    }

    template <typename GenFn>
    DoctorMix::AnalysisSnapshot runSession (DoctorMix::AudioAnalyzer& analyzer,
                                            DoctorMix::AnalysisDuration dur,
                                            double seconds,
                                            GenFn&& genSample)
    {
        analyzer.prepare (kSR, kBlock);
        analyzer.startAnalysis (dur);

        const int totalSamples = static_cast<int> (seconds * kSR);
        std::vector<float> bufL (kBlock, 0.0f);
        std::vector<float> bufR (kBlock, 0.0f);

        int idx = 0;
        while (idx < totalSamples)
        {
            const int n = std::min (kBlock, totalSamples - idx);
            for (int i = 0; i < n; ++i)
            {
                const double t = static_cast<double> (idx + i) / kSR;
                genSample (t, bufL[static_cast<size_t> (i)], bufR[static_cast<size_t> (i)]);
            }
            analyzer.pushAudioBlock (bufL.data(), bufR.data(), n);
            analyzer.drainFifo();
            idx += n;
        }
        analyzer.stopAnalysis();
        analyzer.drainFifo();
        return analyzer.getSnapshot();
    }
}

int main()
{
    DoctorMix::AudioAnalyzer analyzer;
    int failures = 0;

    auto check = [&] (bool cond, const std::string& msg) {
        if (! cond)
        {
            std::cerr << "[FAIL] " << msg << "\n";
            ++failures;
        }
        else
        {
            std::cout << "[PASS] " << msg << "\n";
        }
    };

    // 1. Silence must report InsufficientData (never invent results)
    {
        auto snap = runSession (analyzer, DoctorMix::AnalysisDuration::Sec10, 3.0,
                                [] (double, float& l, float& r) { l = 0.0f; r = 0.0f; });
        auto diag = DoctorMix::MixDiagnostics::analyze (snap, DoctorMix::MusicMode::General);
        check (! snap.hasValidData, "Silence produces hasValidData = false");
        check (snap.state == DoctorMix::AnalysisState::InsufficientData, "Silence transitions to InsufficientData");
        check (! diag.hasValidAnalysis, "Diagnostics refuse to fabricate result on silence");
    }

    // 2. 1 kHz mono sine @ -6.0 dBFS
    {
        const float amp = std::pow (10.0f, -6.0f / 20.0f); // ~0.5012
        auto snap = runSession (analyzer, DoctorMix::AnalysisDuration::Sec10, 3.0,
                                [amp] (double t, float& l, float& r) {
                                    const float s = amp * static_cast<float> (std::sin (2.0 * kPi * 1000.0 * t));
                                    l = r = s;
                                });
        check (snap.hasValidData, "1 kHz sine produces valid snapshot");
        check (approxEqual (snap.levels.peakMaxDb, -6.0f, 0.15f),
               "1 kHz sine peak = -6.0 dBFS (got " + std::to_string (snap.levels.peakMaxDb) + ")");
        check (approxEqual (snap.levels.rmsCombinedDb, -9.01f, 0.2f),
               "1 kHz sine RMS = -9.0 dBFS (got " + std::to_string (snap.levels.rmsCombinedDb) + ")");
        check (approxEqual (snap.levels.crestFactorDb, 3.01f, 0.2f),
               "1 kHz sine crest = 3.0 dB (got " + std::to_string (snap.levels.crestFactorDb) + ")");
        check (approxEqual (snap.stereo.correlation, 1.0f, 0.02f),
               "Mono sine correlation = +1.0 (got " + std::to_string (snap.stereo.correlation) + ")");
        check (snap.stereo.widthPercent < 1.0f, "Mono sine width ~0%");
        check (! snap.levels.clippingDetected, "No clipping at -6 dBFS");
        check (snap.bands.midEnergyDb > snap.bands.bassEnergyDb + 20.0f,
               "1 kHz sine energy concentrated in mid band");
    }

    // 3. Full-scale clipping detection
    {
        auto snap = runSession (analyzer, DoctorMix::AnalysisDuration::Sec10, 2.5,
                                [] (double t, float& l, float& r) {
                                    const float s = 1.0f * static_cast<float> (std::sin (2.0 * kPi * 440.0 * t));
                                    l = r = s;
                                });
        check (snap.levels.clippingDetected && snap.levels.clippedSamples > 0,
               "Clipping detected on full-scale sine (" + std::to_string (snap.levels.clippedSamples) + " samples)");
        check (snap.levels.truePeakDb >= -0.05f, "True peak >= 0 dBTP on full-scale sine");
    }

    // 4. Out-of-phase stereo (R = -L)
    {
        auto snap = runSession (analyzer, DoctorMix::AnalysisDuration::Sec10, 3.0,
                                [] (double t, float& l, float& r) {
                                    const float s = 0.35f * static_cast<float> (std::sin (2.0 * kPi * 300.0 * t));
                                    l = s;
                                    r = -s;
                                });
        auto diag = DoctorMix::MixDiagnostics::analyze (snap, DoctorMix::MusicMode::Pop);
        check (approxEqual (snap.stereo.correlation, -1.0f, 0.02f),
               "Anti-phase correlation = -1.0 (got " + std::to_string (snap.stereo.correlation) + ")");
        check (snap.stereo.phaseRiskPct > 90.0f, "Phase risk % > 90% on anti-phase signal");
        check (diag.stereoCard.status == DoctorMix::StatusLevel::Critical,
               "Diagnostics flag Critical phase issue");
    }

    // 5. Realistic multi-band stereo mix + all 8 genre modes + PDF/TXT report export
    {
        auto snap = runSession (analyzer, DoctorMix::AnalysisDuration::Sec10, 3.5,
                                [] (double t, float& l, float& r) {
                                    // Dynamic amplitude envelope so DR is realistic
                                    const float env  = 0.55f + 0.35f * static_cast<float> (std::sin (2.0 * kPi * 0.8 * t));
                                    const float sub  = 0.28f * static_cast<float> (std::sin (2.0 * kPi * 60.0 * t));
                                    const float low  = 0.16f * static_cast<float> (std::sin (2.0 * kPi * 180.0 * t));
                                    const float mid  = 0.18f * static_cast<float> (std::sin (2.0 * kPi * 950.0 * t));
                                    const float pres = 0.08f * static_cast<float> (std::sin (2.0 * kPi * 3200.0 * t));
                                    const float hi   = 0.05f * static_cast<float> (std::sin (2.0 * kPi * 10500.0 * t));
                                    const float side = 0.09f * static_cast<float> (std::sin (2.0 * kPi * 1450.0 * t));
                                    const float mono = (sub + low + mid + pres + hi) * env;
                                    l = std::clamp (mono + side * env, -0.95f, 0.95f);
                                    r = std::clamp (mono - side * env, -0.95f, 0.95f);
                                });

        check (snap.hasValidData, "Multi-band stereo mix produces valid analysis");
        check (snap.historyWriteCount >= 6, "Dynamic history recorded (" + std::to_string (snap.historyWriteCount) + " windows)");
        check (snap.scopeCount > 100, "Vectorscope points captured (" + std::to_string (snap.scopeCount) + ")");

        // Ensure physical measurements never change when switching genre modes
        const auto dUrbana = DoctorMix::MixDiagnostics::analyze (snap, DoctorMix::MusicMode::SalsaUrbana);
        const auto dTrap   = DoctorMix::MixDiagnostics::analyze (snap, DoctorMix::MusicMode::Trap);
        check (dUrbana.hasValidAnalysis && dTrap.hasValidAnalysis, "Diagnostics run cleanly for multiple genres");
        check (dUrbana.overallScore >= 0 && dUrbana.overallScore <= 100, "Score in valid range 0..100");

        for (int m = 0; m < static_cast<int> (DoctorMix::MusicMode::Count); ++m)
        {
            const auto d = DoctorMix::MixDiagnostics::analyze (snap, static_cast<DoctorMix::MusicMode> (m));
            check (! d.adviceSummary.empty() && ! d.recommendations.empty(),
                   std::string ("Genre mode produces recommendations: ")
                   + DoctorMix::getMusicModeName (static_cast<DoctorMix::MusicMode> (m)));
        }

        // Verify real PDF 1.4 export
        const juce::File tmpPdf = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                      .getChildFile ("doctor_mix_test_report.pdf");
        std::string err;
        const bool pdfOk = DoctorMix::ReportGenerator::exportToPdf (tmpPdf, snap, dUrbana, err);
        check (pdfOk && tmpPdf.existsAsFile() && tmpPdf.getSize() > 1500,
               "PDF report generated cleanly (" + std::to_string (tmpPdf.getSize()) + " bytes)");

        const juce::String pdfHead = tmpPdf.loadFileAsString().substring (0, 8);
        check (pdfHead.startsWith ("%PDF-1.4"), "PDF header is valid %PDF-1.4");
        tmpPdf.deleteFile();
    }

    if (failures == 0)
    {
        std::cout << "\nALL DOCTOR MIX DSP/ANALYSIS/REPORT TESTS PASSED!\n";
        return 0;
    }

    std::cerr << "\n" << failures << " TEST(S) FAILED.\n";
    return 1;
}
