#pragma once

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <atomic>
#include <vector>
#include "../Utilities/Constants.h"
#include "FFTAnalyzer.h"
#include "LevelAnalyzer.h"
#include "StereoAnalyzer.h"
#include "DynamicAnalyzer.h"

namespace DoctorMix
{
    /**
     * Thread-safe coordinator between the DAW audio thread and the GUI/analysis thread.
     *
     * Audio thread: pushAudioBlock() ONLY writes into a lock-free AbstractFifo.
     * Non-audio thread: drainFifo() processes samples through FFT, Level, Stereo,
     * and Dynamic analyzers and produces an AnalysisSnapshot.
     */
    class AudioAnalyzer
    {
    public:
        AudioAnalyzer();

        void prepare (double sampleRate, int maxBlockSize);
        void startAnalysis (AnalysisDuration duration);
        void stopAnalysis();
        void resetAnalysis();

        // Real-time safe: NO allocations, NO locks, NO FFT.
        void pushAudioBlock (const float* left, const float* right, int numSamples) noexcept;
        void pushAudioBuffer (const juce::AudioBuffer<float>& buffer) noexcept;

        // Called on GUI timer (~30 Hz) or synchronously in unit tests.
        void drainFifo();

        AnalysisSnapshot getSnapshot() const;
        AnalysisState    getState() const noexcept { return state; }
        bool             didSessionJustComplete() noexcept
        {
            const bool v = sessionJustCompleted;
            sessionJustCompleted = false;
            return v;
        }

    private:
        void processSamplePair (float left, float right);
        void finalizeSession();

        // Lock-free SPSC ring buffer
        juce::AbstractFifo fifo { DSPConstants::kRingBufferSamples };
        std::vector<float> fifoL;
        std::vector<float> fifoR;
        std::vector<float> drainScratchL;
        std::vector<float> drainScratchR;

        std::atomic<double> atomicSampleRate { DSPConstants::kDefaultSampleRate };
        std::atomic<uint64_t> droppedSamples { 0 };

        double sampleRate = DSPConstants::kDefaultSampleRate;
        AnalysisState state = AnalysisState::Idle;
        AnalysisDuration currentDuration = AnalysisDuration::Sec30;
        float targetSeconds = 30.0f;
        uint64_t elapsedSamples = 0;
        uint64_t activeSamples = 0;
        uint64_t totalFramesAnalyzed = 0;
        bool sessionJustCompleted = false;

        // Gate counter to distinguish real active audio from silence
        int gateWindowCount = 0;
        double gateSumSq = 0.0;
        bool gateActive = false;

        FFTAnalyzer     fftAnalyzer;
        LevelAnalyzer   levelAnalyzer;
        StereoAnalyzer  stereoAnalyzer;
        DynamicAnalyzer dynamicAnalyzer;

        mutable juce::CriticalSection snapshotLock; // Only used on non-audio thread!
        AnalysisSnapshot cachedSnapshot;
    };
}
