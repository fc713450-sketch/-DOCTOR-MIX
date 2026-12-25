#pragma once

#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class FFTAnalyzer
    {
    public:
        FFTAnalyzer();

        void prepare (double sampleRate);
        void resetSession();
        void resetAll();

        // Push stereo sample pair (non-audio thread)
        void pushSample (float left, float right, bool recordSession);

        // Populate spectrum arrays & band metrics into snapshot
        void fillSnapshot (AnalysisSnapshot& snapshot) const;

        bool hasNewFrame() const noexcept { return hasAnyFrame; }

    private:
        void processFFTBlock (bool recordSession);
        void mapBinsToDisplay (const std::array<float, DSPConstants::kFFTBins>& linearMag,
                               std::array<float, DSPConstants::kSpectrumPoints>& outDb,
                               bool smooth, float smoothAlpha);
        float integrateBandPower (const std::array<double, DSPConstants::kFFTBins>& powerSum,
                                  double frameCount, float lowHz, float highHz) const;
        float linearPowerToDb (double power) const noexcept;

        double sampleRate = DSPConstants::kDefaultSampleRate;
        juce::dsp::FFT forwardFFT { DSPConstants::kFFTOrder };
        juce::dsp::WindowingFunction<float> window { static_cast<size_t> (DSPConstants::kFFTSize),
                                                     juce::dsp::WindowingFunction<float>::hann,
                                                     false };

        std::array<float, DSPConstants::kFFTSize> ringMid {};
        std::array<float, DSPConstants::kFFTSize> ringSide {};
        std::array<float, DSPConstants::kFFTSize> fftWorkMid {};
        std::array<float, DSPConstants::kFFTSize> fftWorkSide {};
        std::array<float, DSPConstants::kFFTSize> fftWorkStereo {};

        // Per-frame linear magnitudes (|X[k]|)
        std::array<float, DSPConstants::kFFTBins> magMid {};
        std::array<float, DSPConstants::kFFTBins> magSide {};
        std::array<float, DSPConstants::kFFTBins> magStereo {};

        // Session accumulators for exact Parseval band power integration
        std::array<double, DSPConstants::kFFTBins> powerAccumStereo {};
        std::array<double, DSPConstants::kFFTBins> powerAccumMid {};
        std::array<double, DSPConstants::kFFTBins> powerAccumSide {};
        double sessionFrameCount = 0.0;

        // Live display buffers (dBFS)
        std::array<float, DSPConstants::kSpectrumPoints> liveSpectrumDb {};
        std::array<float, DSPConstants::kSpectrumPoints> avgSpectrumDb {};
        std::array<float, DSPConstants::kSpectrumPoints> peakHoldDb {};
        std::array<float, DSPConstants::kSpectrumPoints> midDisplayDb {};
        std::array<float, DSPConstants::kSpectrumPoints> sideDisplayDb {};
        std::array<float, DSPConstants::kSpectrumPoints> displayFreqsHz {};

        int writeIndex   = 0;
        int hopCounter   = 0;
        int hopSize      = DSPConstants::kFFTSize / 2;
        bool hasAnyFrame = false;
        double windowEnergyNorm = 1.0;
    };
}
