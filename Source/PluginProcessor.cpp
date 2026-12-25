#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Analysis/MixDiagnostics.h"

DoctorMixAudioProcessor::DoctorMixAudioProcessor()
    : AudioProcessor (BusesProperties()
                      .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    cachedDiagnosis = DoctorMix::MixDiagnostics::analyze (audioAnalyzer.getSnapshot(), selectedMode);
}

DoctorMixAudioProcessor::~DoctorMixAudioProcessor() = default;

const juce::String DoctorMixAudioProcessor::getName() const
{
    return DoctorMix::Brand::kPluginName;
}

bool DoctorMixAudioProcessor::acceptsMidi() const  { return false; }
bool DoctorMixAudioProcessor::producesMidi() const { return false; }
bool DoctorMixAudioProcessor::isMidiEffect() const { return false; }
double DoctorMixAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int DoctorMixAudioProcessor::getNumPrograms() { return 1; }
int DoctorMixAudioProcessor::getCurrentProgram() { return 0; }
void DoctorMixAudioProcessor::setCurrentProgram (int) {}
const juce::String DoctorMixAudioProcessor::getProgramName (int) { return {}; }
void DoctorMixAudioProcessor::changeProgramName (int, const juce::String&) {}

void DoctorMixAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    audioAnalyzer.prepare (sampleRate, samplesPerBlock);
}

void DoctorMixAudioProcessor::releaseResources()
{
    // Nothing to release dynamically
}

bool DoctorMixAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainIn  = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();

    if (mainIn != mainOut)
        return false;

    return mainOut == juce::AudioChannelSet::mono()
        || mainOut == juce::AudioChannelSet::stereo();
}

void DoctorMixAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    midiMessages.clear();

    // PASSIVE ANALYZER: Push samples into lock-free ring buffer.
    // Audio buffer is NEVER modified!
    audioAnalyzer.pushAudioBuffer (buffer);
}

void DoctorMixAudioProcessor::startOrToggleAnalysis()
{
    if (audioAnalyzer.getState() == DoctorMix::AnalysisState::Analyzing)
        audioAnalyzer.stopAnalysis();
    else
        audioAnalyzer.startAnalysis (selectedDuration);

    drainAnalyzerAndRefreshDiagnostics();
}

void DoctorMixAudioProcessor::setMusicMode (DoctorMix::MusicMode mode)
{
    selectedMode = mode;
    // Re-evaluate interpretation immediately WITHOUT altering physical measurements!
    const auto snap = audioAnalyzer.getSnapshot();
    const auto diag = DoctorMix::MixDiagnostics::analyze (snap, selectedMode);
    const juce::ScopedLock sl (diagnosisLock);
    cachedDiagnosis = diag;
}

void DoctorMixAudioProcessor::setAnalysisDuration (DoctorMix::AnalysisDuration duration)
{
    selectedDuration = duration;
}

void DoctorMixAudioProcessor::drainAnalyzerAndRefreshDiagnostics()
{
    audioAnalyzer.drainFifo();
    const auto snap = audioAnalyzer.getSnapshot();
    const auto diag = DoctorMix::MixDiagnostics::analyze (snap, selectedMode);

    const juce::ScopedLock sl (diagnosisLock);
    cachedDiagnosis = diag;
}

DoctorMix::AnalysisSnapshot DoctorMixAudioProcessor::getLatestSnapshot() const
{
    return audioAnalyzer.getSnapshot();
}

DoctorMix::MixDiagnosisResult DoctorMixAudioProcessor::getLatestDiagnosis() const
{
    const juce::ScopedLock sl (diagnosisLock);
    return cachedDiagnosis;
}

bool DoctorMixAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* DoctorMixAudioProcessor::createEditor()
{
    return new DoctorMixAudioProcessorEditor (*this);
}

void DoctorMixAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    juce::ValueTree state ("DoctorMixState");
    state.setProperty ("mode",     static_cast<int> (selectedMode), nullptr);
    state.setProperty ("duration", static_cast<int> (selectedDuration), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void DoctorMixAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        auto state = juce::ValueTree::fromXml (*xml);
        if (state.isValid())
        {
            const int m = state.getProperty ("mode", static_cast<int> (DoctorMix::MusicMode::SalsaUrbana));
            const int d = state.getProperty ("duration", static_cast<int> (DoctorMix::AnalysisDuration::Sec30));

            if (m >= 0 && m < static_cast<int> (DoctorMix::MusicMode::Count))
                selectedMode = static_cast<DoctorMix::MusicMode> (m);
            if (d >= 0 && d < static_cast<int> (DoctorMix::AnalysisDuration::Count))
                selectedDuration = static_cast<DoctorMix::AnalysisDuration> (d);

            drainAnalyzerAndRefreshDiagnostics();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DoctorMixAudioProcessor();
}
