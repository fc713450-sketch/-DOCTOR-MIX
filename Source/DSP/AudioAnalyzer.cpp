#include "AudioAnalyzer.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    AudioAnalyzer::AudioAnalyzer()
    {
        fifoL.assign (DSPConstants::kRingBufferSamples, 0.0f);
        fifoR.assign (DSPConstants::kRingBufferSamples, 0.0f);
        drainScratchL.assign (8192, 0.0f);
        drainScratchR.assign (8192, 0.0f);
        cachedSnapshot.liveSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.avgSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.peakHoldSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.midSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.sideSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.rmsHistoryDb.fill (DSPConstants::kMinDb);
    }

    void AudioAnalyzer::prepare (double newSampleRate, int /*maxBlockSize*/)
    {
        const double sr = (newSampleRate > 8000.0) ? newSampleRate : DSPConstants::kDefaultSampleRate;
        atomicSampleRate.store (sr, std::memory_order_release);
        sampleRate = sr;

        fifo.reset();
        fftAnalyzer.prepare (sr);
        levelAnalyzer.prepare (sr);
        stereoAnalyzer.prepare (sr);
        dynamicAnalyzer.prepare (sr);

        const juce::ScopedLock sl (snapshotLock);
        cachedSnapshot.sampleRate = sr;
    }

    void AudioAnalyzer::startAnalysis (AnalysisDuration duration)
    {
        currentDuration = duration;
        targetSeconds = getDurationSeconds (duration);
        elapsedSamples = 0;
        activeSamples = 0;
        totalFramesAnalyzed = 0;
        gateWindowCount = 0;
        gateSumSq = 0.0;
        gateActive = false;
        sessionJustCompleted = false;

        fftAnalyzer.resetSession();
        levelAnalyzer.resetSession();
        stereoAnalyzer.resetSession();
        dynamicAnalyzer.resetSession();

        state = AnalysisState::Analyzing;

        const juce::ScopedLock sl (snapshotLock);
        cachedSnapshot.state = state;
        cachedSnapshot.hasValidData = false;
        cachedSnapshot.elapsedSeconds = 0.0f;
        cachedSnapshot.activeSeconds = 0.0f;
        cachedSnapshot.targetSeconds = targetSeconds;
        cachedSnapshot.progress01 = 0.0f;
        cachedSnapshot.totalFramesAnalyzed = 0;
        cachedSnapshot.levels = LevelAndDynamicMetrics {};
        cachedSnapshot.stereo = StereoMetrics {};
        cachedSnapshot.bands = BandMetrics {};
        cachedSnapshot.vocal = VocalEstimateMetrics {};
        cachedSnapshot.avgSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.rmsHistoryDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.crestHistoryDb.fill (0.0f);
        cachedSnapshot.historyWriteCount = 0;
    }

    void AudioAnalyzer::stopAnalysis()
    {
        if (state == AnalysisState::Analyzing)
            finalizeSession();
    }

    void AudioAnalyzer::resetAnalysis()
    {
        state = AnalysisState::Idle;
        elapsedSamples = 0;
        activeSamples = 0;
        totalFramesAnalyzed = 0;
        gateWindowCount = 0;
        gateSumSq = 0.0;
        gateActive = false;
        sessionJustCompleted = false;

        fftAnalyzer.resetAll();
        levelAnalyzer.resetAll();
        stereoAnalyzer.resetAll();
        dynamicAnalyzer.resetAll();

        const juce::ScopedLock sl (snapshotLock);
        const double sr = cachedSnapshot.sampleRate;
        cachedSnapshot = AnalysisSnapshot {};
        cachedSnapshot.sampleRate = sr;
        cachedSnapshot.liveSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.avgSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.peakHoldSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.midSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.sideSpectrumDb.fill (DSPConstants::kMinDb);
        cachedSnapshot.rmsHistoryDb.fill (DSPConstants::kMinDb);
    }

    void AudioAnalyzer::pushAudioBlock (const float* left, const float* right, int numSamples) noexcept
    {
        if (numSamples <= 0 || left == nullptr)
            return;

        const float* rightPtr = (right != nullptr) ? right : left;

        int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
        fifo.prepareToWrite (numSamples, start1, size1, start2, size2);

        const int written = size1 + size2;
        if (written < numSamples)
            droppedSamples.fetch_add (static_cast<uint64_t> (numSamples - written), std::memory_order_relaxed);

        for (int i = 0; i < size1; ++i)
        {
            const float l = std::isfinite (left[i]) ? left[i] : 0.0f;
            const float r = std::isfinite (rightPtr[i]) ? rightPtr[i] : 0.0f;
            fifoL[static_cast<size_t> (start1 + i)] = l;
            fifoR[static_cast<size_t> (start1 + i)] = r;
        }
        for (int i = 0; i < size2; ++i)
        {
            const int srcIdx = size1 + i;
            const float l = std::isfinite (left[srcIdx]) ? left[srcIdx] : 0.0f;
            const float r = std::isfinite (rightPtr[srcIdx]) ? rightPtr[srcIdx] : 0.0f;
            fifoL[static_cast<size_t> (start2 + i)] = l;
            fifoR[static_cast<size_t> (start2 + i)] = r;
        }

        if (written > 0)
            fifo.finishedWrite (written);
    }

    void AudioAnalyzer::pushAudioBuffer (const juce::AudioBuffer<float>& buffer) noexcept
    {
        const int numCh = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();
        if (numCh <= 0 || numSamples <= 0)
            return;

        const float* left  = buffer.getReadPointer (0);
        const float* right = (numCh > 1) ? buffer.getReadPointer (1) : left;
        pushAudioBlock (left, right, numSamples);
    }

    void AudioAnalyzer::drainFifo()
    {
        const double currentSr = atomicSampleRate.load (std::memory_order_acquire);
        if (std::fabs (currentSr - sampleRate) > 1.0)
        {
            sampleRate = currentSr;
            fftAnalyzer.prepare (sampleRate);
            levelAnalyzer.prepare (sampleRate);
            stereoAnalyzer.prepare (sampleRate);
            dynamicAnalyzer.prepare (sampleRate);
        }

        int available = fifo.getNumReady();
        while (available > 0)
        {
            const int toRead = std::min (available, static_cast<int> (drainScratchL.size()));
            int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
            fifo.prepareToRead (toRead, start1, size1, start2, size2);

            for (int i = 0; i < size1; ++i)
            {
                drainScratchL[static_cast<size_t> (i)] = fifoL[static_cast<size_t> (start1 + i)];
                drainScratchR[static_cast<size_t> (i)] = fifoR[static_cast<size_t> (start1 + i)];
            }
            for (int i = 0; i < size2; ++i)
            {
                drainScratchL[static_cast<size_t> (size1 + i)] = fifoL[static_cast<size_t> (start2 + i)];
                drainScratchR[static_cast<size_t> (size1 + i)] = fifoR[static_cast<size_t> (start2 + i)];
            }

            const int readCount = size1 + size2;
            fifo.finishedRead (readCount);

            for (int i = 0; i < readCount; ++i)
            {
                processSamplePair (drainScratchL[static_cast<size_t> (i)],
                                   drainScratchR[static_cast<size_t> (i)]);
            }

            available -= readCount;
        }

        // Update immutable snapshot for GUI & Analysis layer
        AnalysisSnapshot snap;
        {
            const juce::ScopedLock sl (snapshotLock);
            snap = cachedSnapshot;
        }

        snap.state = state;
        snap.sampleRate = sampleRate;
        snap.elapsedSeconds = static_cast<float> (static_cast<double> (elapsedSamples) / sampleRate);
        snap.activeSeconds  = static_cast<float> (static_cast<double> (activeSamples) / sampleRate);
        snap.targetSeconds  = targetSeconds;
        snap.totalFramesAnalyzed = totalFramesAnalyzed;

        if (state == AnalysisState::Analyzing && targetSeconds > 0.0f)
            snap.progress01 = std::clamp (snap.elapsedSeconds / targetSeconds, 0.0f, 1.0f);
        else if (state == AnalysisState::Completed)
            snap.progress01 = 1.0f;
        else if (state == AnalysisState::Analyzing && targetSeconds <= 0.0f)
            snap.progress01 = std::fmod (snap.elapsedSeconds * 0.2f, 1.0f);
        else
            snap.progress01 = 0.0f;

        levelAnalyzer.fillSnapshot (snap);
        stereoAnalyzer.fillSnapshot (snap);
        dynamicAnalyzer.fillSnapshot (snap);
        fftAnalyzer.fillSnapshot (snap);

        snap.hasValidData = (snap.activeSeconds >= DSPConstants::kMinValidSeconds
                             && snap.levels.rmsCombinedDb > -90.0f);

        const juce::ScopedLock sl (snapshotLock);
        cachedSnapshot = snap;
    }

    void AudioAnalyzer::processSamplePair (float left, float right)
    {
        const bool recording = (state == AnalysisState::Analyzing);

        fftAnalyzer.pushSample (left, right, recording);
        levelAnalyzer.pushSample (left, right, recording);
        stereoAnalyzer.pushSample (left, right, recording);
        dynamicAnalyzer.pushSample (left, right, recording);

        if (! recording)
            return;

        ++elapsedSamples;
        ++totalFramesAnalyzed;

        // Track active (non-silent) audio using a 50 ms RMS gate
        const int gateLen = std::max (64, static_cast<int> (0.05 * sampleRate));
        gateSumSq += 0.5 * (static_cast<double> (left) * static_cast<double> (left)
                            + static_cast<double> (right) * static_cast<double> (right));
        if (++gateWindowCount >= gateLen)
        {
            const double meanSq = gateSumSq / static_cast<double> (gateLen);
            const float db = (meanSq > 1.0e-12) ? static_cast<float> (10.0 * std::log10 (meanSq)) : -120.0f;
            gateActive = (db >= DSPConstants::kMinActiveSignalDb);
            if (gateActive)
                activeSamples += static_cast<uint64_t> (gateWindowCount);
            gateWindowCount = 0;
            gateSumSq = 0.0;
        }

        // Auto-finish when target duration is reached
        if (targetSeconds > 0.0f)
        {
            const uint64_t targetSamples = static_cast<uint64_t> (static_cast<double> (targetSeconds) * sampleRate);
            if (elapsedSamples >= targetSamples)
                finalizeSession();
        }
    }

    void AudioAnalyzer::finalizeSession()
    {
        const float activeSec = static_cast<float> (static_cast<double> (activeSamples) / sampleRate);
        if (activeSec < DSPConstants::kMinValidSeconds)
            state = AnalysisState::InsufficientData;
        else
            state = AnalysisState::Completed;

        sessionJustCompleted = true;
    }

    AnalysisSnapshot AudioAnalyzer::getSnapshot() const
    {
        const juce::ScopedLock sl (snapshotLock);
        return cachedSnapshot;
    }
}
