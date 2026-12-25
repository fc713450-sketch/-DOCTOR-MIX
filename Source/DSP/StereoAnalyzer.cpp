#include "StereoAnalyzer.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    void StereoAnalyzer::prepare (double newSampleRate)
    {
        sampleRate = (newSampleRate > 8000.0) ? newSampleRate : DSPConstants::kDefaultSampleRate;
        liveAlpha = 1.0 - std::exp (-1.0 / (0.20 * sampleRate));
        winSize = std::max (256, static_cast<int> (0.25 * sampleRate));
        scopeDecimFactor = std::max (1, static_cast<int> (sampleRate / 6000.0));
        resetAll();
    }

    void StereoAnalyzer::resetSession()
    {
        sessLR = sessLL = sessRR = sessMM = sessSS = 0.0;
        sessSamples = 0;
        winCounter = 0;
        winLR = winLL = winRR = 0.0;
        minCorr = 1.0f;
        totalCorrWindows = 0;
        negativeCorrWindows = 0;
    }

    void StereoAnalyzer::resetAll()
    {
        liveLR = liveLL = liveRR = 0.0;
        liveCorrelation = 1.0f;
        scopeL.fill (0.0f);
        scopeR.fill (0.0f);
        scopeWriteIdx = 0;
        scopeDecim = 0;
        scopeValidCount = 0;
        resetSession();
    }

    void StereoAnalyzer::pushSample (float left, float right, bool recordSession)
    {
        const double l = static_cast<double> (left);
        const double r = static_cast<double> (right);
        const double ll = l * l;
        const double rr = r * r;
        const double lr = l * r;

        // Live correlation
        liveLR += liveAlpha * (lr - liveLR);
        liveLL += liveAlpha * (ll - liveLL);
        liveRR += liveAlpha * (rr - liveRR);
        const double liveDen = std::sqrt (liveLL * liveRR);
        if (liveDen > 1.0e-10)
            liveCorrelation = static_cast<float> (std::clamp (liveLR / liveDen, -1.0, 1.0));

        // Update vectorscope ring (decimated)
        if (++scopeDecim >= scopeDecimFactor)
        {
            scopeDecim = 0;
            scopeL[static_cast<size_t> (scopeWriteIdx)] = left;
            scopeR[static_cast<size_t> (scopeWriteIdx)] = right;
            scopeWriteIdx = (scopeWriteIdx + 1) % DSPConstants::kVectorscopePoints;
            scopeValidCount = std::min (scopeValidCount + 1, DSPConstants::kVectorscopePoints);
        }

        if (! recordSession)
            return;

        const double m = 0.5 * (l + r);
        const double s = 0.5 * (l - r);

        sessLR += lr;
        sessLL += ll;
        sessRR += rr;
        sessMM += m * m;
        sessSS += s * s;
        ++sessSamples;

        // 250 ms active-signal correlation window
        winLR += lr;
        winLL += ll;
        winRR += rr;
        if (++winCounter >= winSize)
        {
            const double wEnergy = 0.5 * (winLL + winRR) / static_cast<double> (winSize);
            if (wEnergy > 1.0e-5) // > -50 dBFS active audio
            {
                const double wDen = std::sqrt (winLL * winRR);
                const float wCorr = (wDen > 1.0e-12)
                    ? static_cast<float> (std::clamp (winLR / wDen, -1.0, 1.0))
                    : 1.0f;
                minCorr = std::min (minCorr, wCorr);
                ++totalCorrWindows;
                if (wCorr < 0.0f)
                    ++negativeCorrWindows;
            }
            winCounter = 0;
            winLR = winLL = winRR = 0.0;
        }
    }

    float StereoAnalyzer::powerToDb (double p) noexcept
    {
        if (p <= 1.0e-12)
            return -120.0f;
        return static_cast<float> (10.0 * std::log10 (p));
    }

    void StereoAnalyzer::fillSnapshot (AnalysisSnapshot& snapshot) const
    {
        snapshot.liveCorrelation = liveCorrelation;
        snapshot.scopeL = scopeL;
        snapshot.scopeR = scopeR;
        snapshot.scopeCount = scopeValidCount;

        if (sessSamples == 0)
            return;

        StereoMetrics& st = snapshot.stereo;
        const double invN = 1.0 / static_cast<double> (sessSamples);

        const double den = std::sqrt (sessLL * sessRR);
        st.correlation = (den > 1.0e-12)
            ? static_cast<float> (std::clamp (sessLR / den, -1.0, 1.0))
            : 1.0f;
        st.minCorrelation = (totalCorrWindows > 0) ? minCorr : st.correlation;

        const double pMid    = sessMM * invN;
        const double pSide   = sessSS * invN;
        const double pStereo = 0.5 * (sessLL + sessRR) * invN;
        const double pMono   = pMid; // Mid = (L+R)/2 is equal to standard -6dB mono sum

        st.midEnergyDb    = powerToDb (pMid);
        st.sideEnergyDb   = powerToDb (pSide);
        st.midSideRatioDb = st.midEnergyDb - st.sideEnergyDb;

        // Width %: classic energy ratio S/(M+S) scaled so a balanced wide mix sits near 70-100%,
        // pure mono = 0%, anti-phase = >100% (clamped 0..150%)
        const double totalMS = pMid + pSide;
        if (totalMS > 1.0e-12)
        {
            const double sideFrac = pSide / totalMS; // 0 = mono, 0.5 = uncorrelated, 1.0 = pure side
            st.widthPercent = static_cast<float> (std::clamp (sideFrac * 200.0, 0.0, 150.0));
        }
        else
        {
            st.widthPercent = 0.0f;
        }

        // L/R Balance (+dB means Right louder, -dB means Left louder)
        const double pL = sessLL * invN;
        const double pR = sessRR * invN;
        st.balanceDb = (pL > 1.0e-12 && pR > 1.0e-12)
            ? static_cast<float> (10.0 * std::log10 (pR / pL))
            : 0.0f;

        // Mono compatibility delta: how many dB drop occurs when summing stereo to mono
        // Uncorrelated = -3 dB, identical mono = 0 dB, severe cancellation < -4 dB
        if (pStereo > 1.0e-12 && pMono > 1.0e-12)
            st.monoCompatDeltaDb = static_cast<float> (10.0 * std::log10 (pMono / pStereo));
        else
            st.monoCompatDeltaDb = 0.0f;

        st.phaseRiskPct = (totalCorrWindows > 0)
            ? static_cast<float> (100.0 * static_cast<double> (negativeCorrWindows) / static_cast<double> (totalCorrWindows))
            : 0.0f;
    }
}
