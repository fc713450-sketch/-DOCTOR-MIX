#include "LevelAnalyzer.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    void LevelAnalyzer::prepare (double newSampleRate)
    {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : DSPConstants::kDefaultSampleRate;

        // 150 ms RMS smoothing time constant for responsive live meters
        liveRmsAlpha  = 1.0 - std::exp (-1.0 / (0.15 * sampleRate));
        // ~18 dB/s peak release
        livePeakDecay = std::pow (10.0, -18.0 / (20.0 * sampleRate));

        updateKWeightingCoefficients (sampleRate);
        resetAll();
    }

    void LevelAnalyzer::updateKWeightingCoefficients (double sr)
    {
        // Stage 1: ITU-R BS.1770-4 pre-filter (high-shelf +4 dB around 1681.97 Hz)
        {
            const double f0   = 1681.974450955533;
            const double G    = 3.999843853973347;
            const double Q    = 0.7071752369554196;
            const double K    = std::tan (3.14159265358979323846 * f0 / sr);
            const double Vh   = std::pow (10.0, G / 20.0);
            const double Vb   = std::pow (Vh, 0.4996667741545416);
            const double a0   = 1.0 + K / Q + K * K;

            Biquad s1;
            s1.b0 = (Vh + Vb * K / Q + K * K) / a0;
            s1.b1 = 2.0 * (K * K - Vh) / a0;
            s1.b2 = (Vh - Vb * K / Q + K * K) / a0;
            s1.a1 = 2.0 * (K * K - 1.0) / a0;
            s1.a2 = (1.0 - K / Q + K * K) / a0;
            kStage1L = s1;
            kStage1R = s1;
        }

        // Stage 2: ITU-R BS.1770-4 RLB high-pass weighting (~38.135 Hz)
        {
            const double f0 = 38.13547087602444;
            const double Q  = 0.5003270373238773;
            const double K  = std::tan (3.14159265358979323846 * f0 / sr);
            const double a0 = 1.0 + K / Q + K * K;

            Biquad s2;
            s2.b0 = 1.0;
            s2.b1 = -2.0;
            s2.b2 = 1.0;
            s2.a1 = 2.0 * (K * K - 1.0) / a0;
            s2.a2 = (1.0 - K / Q + K * K) / a0;
            // Normalize gain by 1/a0
            s2.b0 /= a0;
            s2.b1 /= a0;
            s2.b2 /= a0;
            kStage2L = s2;
            kStage2R = s2;
        }
    }

    void LevelAnalyzer::resetSession()
    {
        sessionSumSqL = 0.0;
        sessionSumSqR = 0.0;
        sessionSumSqK = 0.0;
        sessionSampleCount = 0;
        sessionPeakL = 0.0f;
        sessionPeakR = 0.0f;
        sessionTruePeak = 0.0f;
        clippedSamples = 0;
        kStage1L.reset(); kStage1R.reset();
        kStage2L.reset(); kStage2R.reset();
    }

    void LevelAnalyzer::resetAll()
    {
        livePeakL = 0.0f;
        livePeakR = 0.0f;
        liveRmsSqL = 0.0;
        liveRmsSqR = 0.0;
        for (int i = 0; i < 4; ++i)
        {
            histL[i] = 0.0f;
            histR[i] = 0.0f;
        }
        resetSession();
    }

    float LevelAnalyzer::cubicHermite4xMax (float y0, float y1, float y2, float y3) noexcept
    {
        float maxAbs = std::max (std::fabs (y1), std::fabs (y2));
        // Evaluate Catmull-Rom spline at t = 0.25, 0.50, 0.75 (4x oversampling)
        constexpr float ts[3] = { 0.25f, 0.50f, 0.75f };
        for (float t : ts)
        {
            const float t2 = t * t;
            const float t3 = t2 * t;
            const float v = 0.5f * ((2.0f * y1)
                                    + (-y0 + y2) * t
                                    + (2.0f * y0 - 5.0f * y1 + 4.0f * y2 - y3) * t2
                                    + (-y0 + 3.0f * y1 - 3.0f * y2 + y3) * t3);
            maxAbs = std::max (maxAbs, std::fabs (v));
        }
        return maxAbs;
    }

    void LevelAnalyzer::pushSample (float left, float right, bool recordSession)
    {
        const float absL = std::fabs (left);
        const float absR = std::fabs (right);

        // Live meters (always active)
        livePeakL = (absL > livePeakL) ? absL : static_cast<float> (livePeakL * livePeakDecay);
        livePeakR = (absR > livePeakR) ? absR : static_cast<float> (livePeakR * livePeakDecay);

        const double lSq = static_cast<double> (left) * static_cast<double> (left);
        const double rSq = static_cast<double> (right) * static_cast<double> (right);
        liveRmsSqL += liveRmsAlpha * (lSq - liveRmsSqL);
        liveRmsSqR += liveRmsAlpha * (rSq - liveRmsSqR);

        // Shift history for 4x true-peak estimate
        histL[0] = histL[1]; histL[1] = histL[2]; histL[2] = histL[3]; histL[3] = left;
        histR[0] = histR[1]; histR[1] = histR[2]; histR[2] = histR[3]; histR[3] = right;

        if (! recordSession)
            return;

        sessionSumSqL += lSq;
        sessionSumSqR += rSq;
        ++sessionSampleCount;

        sessionPeakL = std::max (sessionPeakL, absL);
        sessionPeakR = std::max (sessionPeakR, absR);

        const float tpL = cubicHermite4xMax (histL[0], histL[1], histL[2], histL[3]);
        const float tpR = cubicHermite4xMax (histR[0], histR[1], histR[2], histR[3]);
        sessionTruePeak = std::max (sessionTruePeak, std::max (tpL, tpR));

        if (absL >= 0.9995f || absR >= 0.9995f)
            ++clippedSamples;

        const double kL = kStage2L.process (kStage1L.process (static_cast<double> (left)));
        const double kR = kStage2R.process (kStage1R.process (static_cast<double> (right)));
        sessionSumSqK += (kL * kL + kR * kR);
    }

    float LevelAnalyzer::ampToDb (double amp) noexcept
    {
        if (amp <= 1.0e-6)
            return -120.0f;
        return static_cast<float> (20.0 * std::log10 (amp));
    }

    float LevelAnalyzer::powerToDb (double p) noexcept
    {
        if (p <= 1.0e-12)
            return -120.0f;
        return static_cast<float> (10.0 * std::log10 (p));
    }

    float LevelAnalyzer::getLivePeakLeftDb() const noexcept  { return ampToDb (livePeakL); }
    float LevelAnalyzer::getLivePeakRightDb() const noexcept { return ampToDb (livePeakR); }
    float LevelAnalyzer::getLiveRmsLeftDb() const noexcept   { return powerToDb (liveRmsSqL); }
    float LevelAnalyzer::getLiveRmsRightDb() const noexcept  { return powerToDb (liveRmsSqR); }

    void LevelAnalyzer::fillSnapshot (AnalysisSnapshot& snapshot) const
    {
        snapshot.livePeakLeftDb  = getLivePeakLeftDb();
        snapshot.livePeakRightDb = getLivePeakRightDb();
        snapshot.liveRmsLeftDb   = getLiveRmsLeftDb();
        snapshot.liveRmsRightDb  = getLiveRmsRightDb();

        if (sessionSampleCount == 0)
            return;

        LevelAndDynamicMetrics& m = snapshot.levels;
        const double invN = 1.0 / static_cast<double> (sessionSampleCount);
        const double rmsPowL = sessionSumSqL * invN;
        const double rmsPowR = sessionSumSqR * invN;
        const double rmsPowCombined = 0.5 * (rmsPowL + rmsPowR);

        m.peakLeftDb    = ampToDb (sessionPeakL);
        m.peakRightDb   = ampToDb (sessionPeakR);
        m.peakMaxDb     = std::max (m.peakLeftDb, m.peakRightDb);
        m.truePeakDb    = ampToDb (sessionTruePeak);
        m.rmsLeftDb     = powerToDb (rmsPowL);
        m.rmsRightDb    = powerToDb (rmsPowR);
        m.rmsCombinedDb = powerToDb (rmsPowCombined);
        m.clippedSamples   = clippedSamples;
        m.clippingDetected = (clippedSamples > 0 || m.truePeakDb > 0.0f);

        // BS.1770 loudness estimate: -0.691 + 10*log10(mean(zL^2 + zR^2))
        const double meanK = sessionSumSqK * invN;
        m.kWeightedLufsEst = (meanK > 1.0e-12)
            ? static_cast<float> (-0.691 + 10.0 * std::log10 (meanK))
            : -120.0f;
    }
}
