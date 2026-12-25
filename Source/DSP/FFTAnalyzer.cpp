#include "FFTAnalyzer.h"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace DoctorMix
{
    FFTAnalyzer::FFTAnalyzer()
    {
        for (int i = 0; i < DSPConstants::kSpectrumPoints; ++i)
        {
            const float norm = static_cast<float> (i) / static_cast<float> (DSPConstants::kSpectrumPoints - 1);
            displayFreqsHz[static_cast<size_t> (i)] = DSPConstants::kMinFrequencyHz
                * std::pow (DSPConstants::kMaxFrequencyHz / DSPConstants::kMinFrequencyHz, norm);
        }
        resetAll();
    }

    void FFTAnalyzer::prepare (double newSampleRate)
    {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : DSPConstants::kDefaultSampleRate;
        hopSize = DSPConstants::kFFTSize / 2;

        // Compute exact Hann window sum of squares for Parseval normalization:
        // P_total = (2 * sum_{k=1}^{N/2-1} |X[k]|^2) / (N * sum(w[n]^2))
        double sumW2 = 0.0;
        constexpr int N = DSPConstants::kFFTSize;
        for (int n = 0; n < N; ++n)
        {
            const double w = 0.5 * (1.0 - std::cos (2.0 * juce::MathConstants<double>::pi * n / (N - 1)));
            sumW2 += w * w;
        }
        windowEnergyNorm = static_cast<double> (N) * sumW2;
        resetAll();
    }

    void FFTAnalyzer::resetSession()
    {
        powerAccumStereo.fill (0.0);
        powerAccumMid.fill (0.0);
        powerAccumSide.fill (0.0);
        sessionFrameCount = 0.0;
        avgSpectrumDb.fill (DSPConstants::kMinDb);
        peakHoldDb.fill (DSPConstants::kMinDb);
    }

    void FFTAnalyzer::resetAll()
    {
        ringMid.fill (0.0f);
        ringSide.fill (0.0f);
        writeIndex = 0;
        hopCounter = 0;
        hasAnyFrame = false;

        liveSpectrumDb.fill (DSPConstants::kMinDb);
        avgSpectrumDb.fill (DSPConstants::kMinDb);
        peakHoldDb.fill (DSPConstants::kMinDb);
        midDisplayDb.fill (DSPConstants::kMinDb);
        sideDisplayDb.fill (DSPConstants::kMinDb);

        powerAccumStereo.fill (0.0);
        powerAccumMid.fill (0.0);
        powerAccumSide.fill (0.0);
        sessionFrameCount = 0.0;
    }

    void FFTAnalyzer::pushSample (float left, float right, bool recordSession)
    {
        const float mid  = 0.5f * (left + right);
        const float side = 0.5f * (left - right);

        ringMid[static_cast<size_t> (writeIndex)]  = mid;
        ringSide[static_cast<size_t> (writeIndex)] = side;
        writeIndex = (writeIndex + 1) & (DSPConstants::kFFTSize - 1);

        if (++hopCounter >= hopSize)
        {
            hopCounter = 0;
            processFFTBlock (recordSession);
        }
    }

    void FFTAnalyzer::processFFTBlock (bool recordSession)
    {
        constexpr int N = DSPConstants::kFFTSize;
        constexpr int bins = DSPConstants::kFFTBins;

        fftWorkMid.fill (0.0f);
        fftWorkSide.fill (0.0f);

        // Unroll circular buffer into contiguous chronological frame
        for (int i = 0; i < N; ++i)
        {
            const int idx = (writeIndex + i) & (N - 1);
            fftWorkMid[static_cast<size_t> (i)]  = ringMid[static_cast<size_t> (idx)];
            fftWorkSide[static_cast<size_t> (i)] = ringSide[static_cast<size_t> (idx)];
        }

        window.multiplyWithWindowingTable (fftWorkMid.data(), N);
        window.multiplyWithWindowingTable (fftWorkSide.data(), N);

        // JUCE performFrequencyOnlyForwardTransform expects buffer size 2 * N
        std::array<float, N * 2> scratchMid {};
        std::array<float, N * 2> scratchSide {};
        std::copy (fftWorkMid.begin(), fftWorkMid.end(), scratchMid.begin());
        std::copy (fftWorkSide.begin(), fftWorkSide.end(), scratchSide.begin());

        forwardFFT.performFrequencyOnlyForwardTransform (scratchMid.data());
        forwardFFT.performFrequencyOnlyForwardTransform (scratchSide.data());

        // Stereo power per bin: since L = M + S and R = M - S,
        // average stereo power 0.5*(|L|^2 + |R|^2) = |M|^2 + |S|^2.
        for (int k = 0; k < bins; ++k)
        {
            const float m = scratchMid[static_cast<size_t> (k)];
            const float s = scratchSide[static_cast<size_t> (k)];
            magMid[static_cast<size_t> (k)]    = m;
            magSide[static_cast<size_t> (k)]   = s;
            magStereo[static_cast<size_t> (k)] = std::sqrt (m * m + s * s);
        }

        hasAnyFrame = true;

        // Smooth live spectrum display
        mapBinsToDisplay (magStereo, liveSpectrumDb, true, 0.38f);
        mapBinsToDisplay (magMid, midDisplayDb, true, 0.30f);
        mapBinsToDisplay (magSide, sideDisplayDb, true, 0.30f);

        // Update peak hold gently even during live monitoring
        for (int i = 0; i < DSPConstants::kSpectrumPoints; ++i)
        {
            const size_t idx = static_cast<size_t> (i);
            if (liveSpectrumDb[idx] > peakHoldDb[idx])
                peakHoldDb[idx] = liveSpectrumDb[idx];
            else
                peakHoldDb[idx] = std::max (liveSpectrumDb[idx], peakHoldDb[idx] - (recordSession ? 0.0f : 0.15f));
        }

        if (recordSession)
        {
            sessionFrameCount += 1.0;
            for (int k = 0; k < bins; ++k)
            {
                const size_t idx = static_cast<size_t> (k);
                const double m2 = static_cast<double> (magMid[idx]) * static_cast<double> (magMid[idx]);
                const double s2 = static_cast<double> (magSide[idx]) * static_cast<double> (magSide[idx]);
                powerAccumMid[idx]    += m2;
                powerAccumSide[idx]   += s2;
                powerAccumStereo[idx] += (m2 + s2);
            }

            // Compute averaged display spectrum from exact accumulated power
            std::array<float, bins> avgMagLinear {};
            const double invFrames = 1.0 / std::max (1.0, sessionFrameCount);
            for (int k = 0; k < bins; ++k)
                avgMagLinear[static_cast<size_t> (k)] = static_cast<float> (std::sqrt (powerAccumStereo[static_cast<size_t> (k)] * invFrames));

            mapBinsToDisplay (avgMagLinear, avgSpectrumDb, false, 1.0f);
        }
    }

    void FFTAnalyzer::mapBinsToDisplay (const std::array<float, DSPConstants::kFFTBins>& linearMag,
                                        std::array<float, DSPConstants::kSpectrumPoints>& outDb,
                                        bool smooth, float smoothAlpha)
    {
        const double binWidthHz = sampleRate / static_cast<double> (DSPConstants::kFFTSize);
        // Hann coherent gain = 0.5 -> full-scale sine peak gives |X[k]| = 0.25 * N
        const float magNorm = 0.25f * static_cast<float> (DSPConstants::kFFTSize);

        for (int i = 0; i < DSPConstants::kSpectrumPoints; ++i)
        {
            const size_t idx = static_cast<size_t> (i);
            const float fCenter = displayFreqsHz[idx];
            const float fLow  = (i == 0) ? (fCenter * 0.9f) : std::sqrt (displayFreqsHz[idx - 1] * fCenter);
            const float fHigh = (i == DSPConstants::kSpectrumPoints - 1) ? (fCenter * 1.1f) : std::sqrt (fCenter * displayFreqsHz[idx + 1]);

            const int kStart = std::clamp (static_cast<int> (std::floor (fLow / binWidthHz)), 1, DSPConstants::kFFTBins - 1);
            const int kEnd   = std::clamp (static_cast<int> (std::ceil (fHigh / binWidthHz)), kStart, DSPConstants::kFFTBins - 1);

            float peakVal = 0.0f;
            if (fCenter < 120.0f && kStart == kEnd)
            {
                // Linear interpolation at very low frequencies for smooth bass curve
                const double fracBin = std::clamp (static_cast<double> (fCenter) / binWidthHz, 1.0, static_cast<double> (DSPConstants::kFFTBins - 2));
                const int b0 = static_cast<int> (fracBin);
                const float t = static_cast<float> (fracBin - b0);
                peakVal = linearMag[static_cast<size_t> (b0)] * (1.0f - t) + linearMag[static_cast<size_t> (b0 + 1)] * t;
            }
            else
            {
                // RMS-weighted peak blend across bins inside this log column
                double sumSq = 0.0;
                int count = 0;
                for (int k = kStart; k <= kEnd; ++k)
                {
                    const float v = linearMag[static_cast<size_t> (k)];
                    peakVal = std::max (peakVal, v);
                    sumSq += static_cast<double> (v) * static_cast<double> (v);
                    ++count;
                }
                const float rmsVal = (count > 0) ? static_cast<float> (std::sqrt (sumSq / count)) : 0.0f;
                peakVal = 0.55f * peakVal + 0.45f * rmsVal;
            }

            const float normMag = std::max (peakVal / magNorm, DSPConstants::kFloorLinear);
            const float targetDb = std::clamp (20.0f * std::log10 (normMag), DSPConstants::kMinDb, DSPConstants::kMaxDb);

            if (smooth)
            {
                const float alpha = (targetDb > outDb[idx]) ? std::min (1.0f, smoothAlpha * 1.4f) : smoothAlpha * 0.55f;
                outDb[idx] = outDb[idx] + alpha * (targetDb - outDb[idx]);
            }
            else
            {
                outDb[idx] = targetDb;
            }
        }
    }

    float FFTAnalyzer::integrateBandPower (const std::array<double, DSPConstants::kFFTBins>& powerSum,
                                           double frameCount, float lowHz, float highHz) const
    {
        if (frameCount <= 0.0 || windowEnergyNorm <= 0.0)
            return 0.0f;

        const double binWidthHz = sampleRate / static_cast<double> (DSPConstants::kFFTSize);
        const int kStart = std::clamp (static_cast<int> (std::floor (lowHz / binWidthHz)), 1, DSPConstants::kFFTBins - 1);
        const int kEnd   = std::clamp (static_cast<int> (std::ceil (highHz / binWidthHz)), kStart, DSPConstants::kFFTBins - 1);

        double sum = 0.0;
        for (int k = kStart; k <= kEnd; ++k)
            sum += powerSum[static_cast<size_t> (k)];

        // Factor of 2 accounts for negative frequencies
        const double meanPower = (2.0 * sum) / (frameCount * windowEnergyNorm);
        return static_cast<float> (std::max (0.0, meanPower));
    }

    float FFTAnalyzer::linearPowerToDb (double power) const noexcept
    {
        if (power <= 1.0e-12)
            return -120.0f;
        return static_cast<float> (10.0 * std::log10 (power));
    }

    void FFTAnalyzer::fillSnapshot (AnalysisSnapshot& snapshot) const
    {
        snapshot.liveSpectrumDb     = liveSpectrumDb;
        snapshot.avgSpectrumDb      = avgSpectrumDb;
        snapshot.peakHoldSpectrumDb = peakHoldDb;
        snapshot.midSpectrumDb      = midDisplayDb;
        snapshot.sideSpectrumDb     = sideDisplayDb;

        if (sessionFrameCount <= 0.0)
            return;

        BandMetrics& b = snapshot.bands;

        // 6 detailed display bands: Sub, Bass, Low-Mid, Mid, Presence, High
        const std::array<std::pair<float, float>, DSPConstants::kNumBands> bandRanges {{
            { 20.0f,    60.0f },
            { 60.0f,   120.0f },
            { 120.0f,  250.0f },
            { 250.0f, 2000.0f },
            { 2000.0f, 6000.0f },
            { 6000.0f, 20000.0f }
        }};

        double totalBandPower = 0.0;
        std::array<double, DSPConstants::kNumBands> bandPow {};
        for (size_t i = 0; i < DSPConstants::kNumBands; ++i)
        {
            bandPow[i] = integrateBandPower (powerAccumStereo, sessionFrameCount,
                                             bandRanges[i].first, bandRanges[i].second);
            b.bandDb[i] = linearPowerToDb (bandPow[i]);
            totalBandPower += bandPow[i];
        }

        const double totalDb = linearPowerToDb (totalBandPower);
        for (size_t i = 0; i < DSPConstants::kNumBands; ++i)
        {
            b.bandRatioDb[i]  = b.bandDb[i] - static_cast<float> (totalDb);
            b.bandSharePct[i] = (totalBandPower > 1.0e-12)
                ? static_cast<float> (100.0 * bandPow[i] / totalBandPower)
                : 0.0f;
        }

        // Core reference bands used on Overview & Diagnostics
        const float pSub       = integrateBandPower (powerAccumStereo, sessionFrameCount, 20.0f,    60.0f);
        const float pBass      = integrateBandPower (powerAccumStereo, sessionFrameCount, 20.0f,   120.0f);
        const float pLowMid    = integrateBandPower (powerAccumStereo, sessionFrameCount, 120.0f,  250.0f);
        const float pMid       = integrateBandPower (powerAccumStereo, sessionFrameCount, 250.0f, 4000.0f);
        const float pPresence  = integrateBandPower (powerAccumStereo, sessionFrameCount, 2000.0f, 5000.0f);
        const float pSibilance = integrateBandPower (powerAccumStereo, sessionFrameCount, 5000.0f, 9000.0f);
        const float pHigh      = integrateBandPower (powerAccumStereo, sessionFrameCount, 8000.0f, 20000.0f);

        b.subEnergyDb       = linearPowerToDb (pSub);
        b.bassEnergyDb      = linearPowerToDb (pBass);
        b.lowMidEnergyDb    = linearPowerToDb (pLowMid);
        b.midEnergyDb       = linearPowerToDb (pMid);
        b.presenceEnergyDb  = linearPowerToDb (pPresence);
        b.sibilanceEnergyDb = linearPowerToDb (pSibilance);
        b.highEnergyDb      = linearPowerToDb (pHigh);

        // Spectral centroid & flatness (20 Hz - 20 kHz)
        const double binWidthHz = sampleRate / static_cast<double> (DSPConstants::kFFTSize);
        const int kMin = std::max (1, static_cast<int> (20.0 / binWidthHz));
        const int kMax = std::min (DSPConstants::kFFTBins - 1, static_cast<int> (20000.0 / binWidthHz));

        double numCentroid = 0.0;
        double denCentroid = 0.0;
        double sumLog = 0.0;
        double sumLin = 0.0;
        int nBins = 0;

        for (int k = kMin; k <= kMax; ++k)
        {
            const double freq = k * binWidthHz;
            const double p = std::max (1.0e-18, powerAccumStereo[static_cast<size_t> (k)] / sessionFrameCount);
            numCentroid += freq * p;
            denCentroid += p;
            sumLog += std::log (p);
            sumLin += p;
            ++nBins;
        }
        b.spectralCentroidHz = (denCentroid > 1.0e-16) ? static_cast<float> (numCentroid / denCentroid) : 0.0f;
        if (nBins > 0 && sumLin > 1.0e-16)
        {
            const double geomMean = std::exp (sumLog / nBins);
            const double arithMean = sumLin / nBins;
            b.spectralFlatness = static_cast<float> (std::clamp (geomMean / arithMean, 0.0, 1.0));
        }

        // Approximate spectral tilt (dB/octave) from low (100 Hz) to high (8 kHz)
        const float lowAnchor  = b.bassEnergyDb;
        const float highAnchor = b.highEnergyDb;
        b.spectralTiltDbPerOct = (highAnchor - lowAnchor) / 6.6f; // ~6.6 octaves between ~100 Hz and ~10 kHz

        // Vocal estimation metrics (Mid vs Side in vocal range — explicitly an ESTIMATE!)
        const float pMidVocal  = integrateBandPower (powerAccumMid,  sessionFrameCount, 300.0f, 4000.0f);
        const float pSideVocal = integrateBandPower (powerAccumSide, sessionFrameCount, 300.0f, 4000.0f);
        const float pMidPres   = integrateBandPower (powerAccumMid,  sessionFrameCount, 2000.0f, 5000.0f);
        const float pMidSib    = integrateBandPower (powerAccumMid,  sessionFrameCount, 5000.0f, 9000.0f);
        const float pMidMud    = integrateBandPower (powerAccumStereo, sessionFrameCount, 200.0f, 500.0f);

        VocalEstimateMetrics& v = snapshot.vocal;
        v.centerMidRatioDb = linearPowerToDb (pMidVocal) - linearPowerToDb (std::max (pSideVocal, 1.0e-10f));
        v.vocalBandRelDb   = linearPowerToDb (pMidVocal) - static_cast<float> (totalDb);
        v.presenceRelDb    = linearPowerToDb (pMidPres)  - linearPowerToDb (std::max (pMidVocal, 1.0e-10f));
        v.sibilanceRelDb   = linearPowerToDb (pMidSib)   - linearPowerToDb (std::max (pMidVocal, 1.0e-10f));
        v.mudMaskingRelDb  = linearPowerToDb (pMidMud)   - linearPowerToDb (std::max (pMidVocal, 1.0e-10f));
        v.hasSufficientCenter = (totalBandPower > 1.0e-6) && (pMidVocal > 1.0e-7);

        // Combine center prominence + vocal band balance + presence clarity into 0..1 score
        const float bandNorm = std::clamp ((v.vocalBandRelDb + 14.0f) / 10.0f, 0.0f, 1.0f);
        const float midNorm  = std::clamp ((v.centerMidRatioDb + 1.0f) / 11.0f, 0.0f, 1.0f);
        const float presNorm = std::clamp ((v.presenceRelDb + 18.0f) / 12.0f, 0.0f, 1.0f);
        v.vocalScore01 = v.hasSufficientCenter ? std::clamp (0.45f * bandNorm + 0.30f * midNorm + 0.25f * presNorm, 0.0f, 1.0f) : 0.0f;
    }
}
