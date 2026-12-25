#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Utilities/Constants.h"
#include "DSP/AudioAnalyzer.h"

class DoctorMixAudioProcessor : public juce::AudioProcessor
{
public:
    DoctorMixAudioProcessor();
    ~DoctorMixAudioProcessor() override;

    // AudioProcessor overrides
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Control & Data interface for the Editor
    void startOrToggleAnalysis();
    void setMusicMode (DoctorMix::MusicMode mode);
    void setAnalysisDuration (DoctorMix::AnalysisDuration duration);

    DoctorMix::MusicMode getMusicMode() const noexcept { return selectedMode; }
    DoctorMix::AnalysisDuration getAnalysisDuration() const noexcept { return selectedDuration; }

    void drainAnalyzerAndRefreshDiagnostics();
    DoctorMix::AnalysisSnapshot getLatestSnapshot() const;
    DoctorMix::MixDiagnosisResult getLatestDiagnosis() const;

private:
    DoctorMix::AudioAnalyzer      audioAnalyzer;
    DoctorMix::MusicMode          selectedMode     = DoctorMix::MusicMode::SalsaUrbana;
    DoctorMix::AnalysisDuration   selectedDuration = DoctorMix::AnalysisDuration::Sec30;
    DoctorMix::MixDiagnosisResult cachedDiagnosis;

    mutable juce::CriticalSection diagnosisLock;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DoctorMixAudioProcessor)
};
