#include "PluginEditor.h"
#include "Reports/ReportGenerator.h"
#include "Utilities/ColorPalette.h"

DoctorMixAudioProcessorEditor::DoctorMixAudioProcessorEditor (DoctorMixAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    addAndMakeVisible (mainInterface);

    mainInterface.setSelectedMode (audioProcessor.getMusicMode());
    mainInterface.setSelectedDuration (audioProcessor.getAnalysisDuration());

    mainInterface.onAnalyzeClicked = [this] {
        audioProcessor.startOrToggleAnalysis();
        mainInterface.updateUI (audioProcessor.getLatestSnapshot(), audioProcessor.getLatestDiagnosis());
    };

    mainInterface.onModeChanged = [this] (DoctorMix::MusicMode mode) {
        audioProcessor.setMusicMode (mode);
        mainInterface.updateUI (audioProcessor.getLatestSnapshot(), audioProcessor.getLatestDiagnosis());
    };

    mainInterface.onDurationChanged = [this] (DoctorMix::AnalysisDuration dur) {
        audioProcessor.setAnalysisDuration (dur);
    };

    mainInterface.onExportPdf  = [this] { handleExportPdf(); };
    mainInterface.onExportText = [this] { handleExportText(); };

    // Resizable window with sensible limits preserving initial 3:2 reference proportions
    setResizable (true, true);
    setResizeLimits (DoctorMix::Layout::kMinWidth, DoctorMix::Layout::kMinHeight,
                     DoctorMix::Layout::kMaxWidth, DoctorMix::Layout::kMaxHeight);
    setSize (DoctorMix::Layout::kDefaultWidth, DoctorMix::Layout::kDefaultHeight);

    mainInterface.updateUI (audioProcessor.getLatestSnapshot(), audioProcessor.getLatestDiagnosis());
    startTimerHz (30); // Smooth 30 Hz live FFT & meter updates
}

DoctorMixAudioProcessorEditor::~DoctorMixAudioProcessorEditor()
{
    stopTimer();
}

void DoctorMixAudioProcessorEditor::timerCallback()
{
    audioProcessor.drainAnalyzerAndRefreshDiagnostics();
    mainInterface.updateUI (audioProcessor.getLatestSnapshot(), audioProcessor.getLatestDiagnosis());
}

void DoctorMixAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (DoctorMix::Colors::kBgDeepest);
}

void DoctorMixAudioProcessorEditor::resized()
{
    mainInterface.setBounds (getLocalBounds());
}

void DoctorMixAudioProcessorEditor::handleExportPdf()
{
    const auto defaultName = juce::String ("DOCTOR_MIX_Informe_")
                           + juce::Time::getCurrentTime().formatted ("%Y%m%d_%H%M%S")
                           + ".pdf";
    const auto defaultFile = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                 .getChildFile (defaultName);

    activeFileChooser = std::make_unique<juce::FileChooser> (
        juce::String::fromUTF8 ("Guardar Informe PDF de DOCTOR MIX"),
        defaultFile,
        "*.pdf");

    const auto flags = juce::FileBrowserComponent::saveMode
                     | juce::FileBrowserComponent::canSelectFiles
                     | juce::FileBrowserComponent::warnAboutOverwriting;

    activeFileChooser->launchAsync (flags, [this] (const juce::FileChooser& chooser) {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;

        if (! file.hasFileExtension (".pdf"))
            file = file.withFileExtension (".pdf");

        std::string err;
        const bool ok = DoctorMix::ReportGenerator::exportToPdf (
            file,
            audioProcessor.getLatestSnapshot(),
            audioProcessor.getLatestDiagnosis(),
            err);

        if (ok)
            mainInterface.setExportStatus ("PDF exportado correctamente: " + file.getFileName(), false);
        else
            mainInterface.setExportStatus (juce::String::fromUTF8 (err.c_str()), true);
    });
}

void DoctorMixAudioProcessorEditor::handleExportText()
{
    const auto defaultName = juce::String ("DOCTOR_MIX_Informe_")
                           + juce::Time::getCurrentTime().formatted ("%Y%m%d_%H%M%S")
                           + ".txt";
    const auto defaultFile = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
                                 .getChildFile (defaultName);

    activeFileChooser = std::make_unique<juce::FileChooser> (
        juce::String::fromUTF8 ("Guardar Informe TXT de DOCTOR MIX"),
        defaultFile,
        "*.txt");

    const auto flags = juce::FileBrowserComponent::saveMode
                     | juce::FileBrowserComponent::canSelectFiles
                     | juce::FileBrowserComponent::warnAboutOverwriting;

    activeFileChooser->launchAsync (flags, [this] (const juce::FileChooser& chooser) {
        auto file = chooser.getResult();
        if (file == juce::File())
            return;

        if (! file.hasFileExtension (".txt"))
            file = file.withFileExtension (".txt");

        std::string err;
        const bool ok = DoctorMix::ReportGenerator::exportToText (
            file,
            audioProcessor.getLatestSnapshot(),
            audioProcessor.getLatestDiagnosis(),
            err);

        if (ok)
            mainInterface.setExportStatus ("TXT exportado correctamente: " + file.getFileName(), false);
        else
            mainInterface.setExportStatus (juce::String::fromUTF8 (err.c_str()), true);
    });
}
