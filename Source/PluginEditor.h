#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <memory>
#include "PluginProcessor.h"
#include "GUI/MainInterface.h"

class DoctorMixAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit DoctorMixAudioProcessorEditor (DoctorMixAudioProcessor& processor);
    ~DoctorMixAudioProcessorEditor() override;

    void paint (juce::Graphics& g) override;
    void resized() override;

private:
    void timerCallback() override;
    void handleExportPdf();
    void handleExportText();

    DoctorMixAudioProcessor& audioProcessor;
    DoctorMix::MainInterface mainInterface;
    std::unique_ptr<juce::FileChooser> activeFileChooser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DoctorMixAudioProcessorEditor)
};
