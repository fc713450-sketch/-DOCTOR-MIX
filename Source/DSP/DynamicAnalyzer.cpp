#include "DynamicAnalyzer.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    void DynamicAnalyzer::prepare (double newSampleRate)
    {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : DSPConstants::kDefaultSampleRate;
        windowSamples = std::max (512, static_cast<int> (0.40 * sampleRate)); // 400 ms BS.1770 momentary block
        activeWindowRmsDb.reserve (512);
        resetAll();
    }

    void DynamicAnalyzer::resetSession()
    {
        windowCount = 0;
        winSumSq = 0.0;
        winPeak = 0.0f;
        activeWindowRmsDb.clear();
        momentaryMaxRmsDb = -120.0f;
        quietestActiveRmsDb = 0.0f;
        rmsHistoryDb.fill (DSPConstants::kMinDb);
        crestHistoryDb.fill (0.0f);
        historyWriteIdx = 0;
        historyCount = 0;
    }

    void DynamicAnalyzer::resetAll()
    {
        resetSession();
    }

    void DynamicAnalyzer::pushSample (float left, float right, bool recordSession)
    {
        if (! recordSession)
            return;

        const double monoSq = 0.5 * (static_cast<double> (left) * static_cast<double> (left)
                                     + static_cast<double> (right) * static_cast<double> (right));
        const float absMax = std::max (std::fabs (left), std::fabs (right));

        winSumSq += monoSq;
        winPeak = std::max (winPeak, absMax);

        if (++windowCount >= windowSamples)
        {
            const double meanSq = winSumSq / static_cast<double> (windowSamples);
            const float rmsDb = (meanSq > 1.0e-12) ? static_cast<float> (10.0 * std::log10 (meanSq)) : -120.0f;
            const float peakDb = (winPeak > 1.0e-6f) ? static_cast<float> (20.0 * std::log10 (winPeak)) : -120.0f;
            const float crestDb = std::max (0.0f, peakDb - rmsDb);

            rmsHistoryDb[static_cast<size_t> (historyWriteIdx)] = std::clamp (rmsDb, DSPConstants::kMinDb, 0.0f);
            crestHistoryDb[static_cast<size_t> (historyWriteIdx)] = std::clamp (crestDb, 0.0f, 30.0f);
            historyWriteIdx = (historyWriteIdx + 1) % DSPConstants::kHistoryPoints;
            historyCount = std::min (historyCount + 1, DSPConstants::kHistoryPoints);

            if (rmsDb > DSPConstants::kMinActiveSignalDb)
            {
                if (activeWindowRmsDb.size() < 4096)
                    activeWindowRmsDb.push_back (rmsDb);

                momentaryMaxRmsDb = std::max (momentaryMaxRmsDb, rmsDb);
                quietestActiveRmsDb = std::min (quietestActiveRmsDb, rmsDb);
            }

            windowCount = 0;
            winSumSq = 0.0;
            winPeak = 0.0f;
        }
    }

    void DynamicAnalyzer::fillSnapshot (AnalysisSnapshot& snapshot) const
    {
        // Unroll history in chronological order
        const int n = historyCount;
        snapshot.historyWriteCount = n;
        snapshot.rmsHistoryDb.fill (DSPConstants::kMinDb);
        snapshot.crestHistoryDb.fill (0.0f);

        for (int i = 0; i < n; ++i)
        {
            const int src = (historyWriteIdx - n + i + DSPConstants::kHistoryPoints) % DSPConstants::kHistoryPoints;
            snapshot.rmsHistoryDb[static_cast<size_t> (i)]   = rmsHistoryDb[static_cast<size_t> (src)];
            snapshot.crestHistoryDb[static_cast<size_t> (i)] = crestHistoryDb[static_cast<size_t> (src)];
        }

        LevelAndDynamicMetrics& m = snapshot.levels;

        // Overall crest factor from session peak - session RMS
        if (m.rmsCombinedDb > -110.0f)
            m.crestFactorDb = std::max (0.0f, m.peakMaxDb - m.rmsCombinedDb);
        else
            m.crestFactorDb = 0.0f;

        if (! activeWindowRmsDb.empty())
        {
            std::vector<float> sorted = activeWindowRmsDb;
            std::sort (sorted.begin(), sorted.end());

            const size_t sz = sorted.size();
            const size_t idxLow  = std::min (sz - 1, static_cast<size_t> (0.10 * static_cast<double> (sz)));
            const size_t idxHigh = std::min (sz - 1, static_cast<size_t> (0.95 * static_cast<double> (sz)));

            const float p10 = sorted[idxLow];
            const float p95 = sorted[idxHigh];

            m.momentaryMaxRmsDb   = momentaryMaxRmsDb;
            m.quietestActiveRmsDb = quietestActiveRmsDb;

            // Combine percentile spread with crest factor when signal is steady (e.g. short test clip)
            const float spreadDb = std::max (0.0f, p95 - p10);
            m.dynamicRangeDb = (sz >= 6 && spreadDb > 0.5f)
                ? std::clamp (spreadDb + 0.35f * m.crestFactorDb, 0.0f, 32.0f)
                : std::clamp (m.crestFactorDb, 0.0f, 32.0f);
        }
        else
        {
            m.momentaryMaxRmsDb   = -120.0f;
            m.quietestActiveRmsDb = -120.0f;
            m.dynamicRangeDb      = 0.0f;
        }

        // Compression estimate: 0 = very open/dynamic (crest >= 16 dB), 1 = heavily squashed (crest <= 4 dB)
        if (m.rmsCombinedDb > -100.0f)
        {
            const float crestNorm = std::clamp ((16.0f - m.crestFactorDb) / 12.0f, 0.0f, 1.0f);
            const float drNorm    = std::clamp ((14.0f - m.dynamicRangeDb) / 10.0f, 0.0f, 1.0f);
            m.compressionEst01    = std::clamp (0.60f * crestNorm + 0.40f * drNorm, 0.0f, 1.0f);
        }
        else
        {
            m.compressionEst01 = 0.0f;
        }
    }
}
