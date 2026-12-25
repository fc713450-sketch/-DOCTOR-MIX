#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "../Utilities/Constants.h"
#include "CustomLookAndFeel.h"
#include "HeaderComponent.h"
#include "NavigationTabs.h"
#include "SpectrumComponent.h"
#include "MeterComponent.h"
#include "AnalysisCards.h"
#include "DetailViews.h"

namespace DoctorMix
{
    /**
     * Iconic large circular metallic-gold play/stop button ("ANALIZAR MEZCLA")
     * with live progress arc and pulsing halo when analyzing.
     */
    class AnalyzeCircleButton : public juce::Button
    {
    public:
        AnalyzeCircleButton();

        void setAnalyzing (bool active, float progress01);
        void paintButton (juce::Graphics& g,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override;

    private:
        bool  analyzing = false;
        float progress  = 0.0f;
    };

    class MainInterface : public juce::Component
    {
    public:
        MainInterface();
        ~MainInterface() override;

        void updateUI (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis);
        void setSelectedMode (MusicMode mode);
        void setSelectedDuration (AnalysisDuration duration);
        void setExportStatus (const juce::String& message, bool isError = false);

        std::function<void()> onAnalyzeClicked;
        std::function<void (MusicMode)> onModeChanged;
        std::function<void (AnalysisDuration)> onDurationChanged;
        std::function<void()> onExportPdf;
        std::function<void()> onExportText;

        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        void showTab (NavigationTab tab);

        DoctorMixLookAndFeel customLnF;

        HeaderComponent     header;
        NavigationTabs      navTabs;

        // Left sidebar controls
        AnalyzeCircleButton analyzeButton;
        juce::ComboBox      modeCombo;
        juce::ComboBox      durationCombo;

        // Overview tab components (matching reference image 1:1)
        SpectrumComponent   overviewSpectrum { false };
        MeterComponent      overviewMeter;
        DiagnosticCard      vocalCard       { VectorIcon::Microphone,       "Voz Principal" };
        DiagnosticCard      bassCard        { VectorIcon::BassClef,         "Graves" };
        DiagnosticCard      midCard         { VectorIcon::Waveform,         "Medios" };
        DiagnosticCard      highCard        { VectorIcon::SunHighs,         "Agudos" };
        DiagnosticCard      dynamicsCard    { VectorIcon::PulseLine,        "Din\xC3\xA1mica" };
        DiagnosticCard      compressionCard { VectorIcon::CompressionDiscs, "Compresi\xC3\xB3n" };
        DiagnosticCard      stereoCard      { VectorIcon::StereoCircles,    "Est\xC3\xA9reo" };
        AdviceCard          adviceCard;

        // Secondary tab views
        VocalView           vocalView;
        FrequenciesView     frequenciesView;
        DynamicsView        dynamicsView;
        StereoView          stereoView;
        ReportView          reportView;

        // Cached layout regions for painting sidebar chrome & footer
        juce::Rectangle<float> sidebarRect;
        juce::Rectangle<float> modeLabelRect;
        juce::Rectangle<float> durationLabelRect;
        juce::Rectangle<float> buttonLabelRect;
        juce::Rectangle<float> statusAreaRect;
        juce::Rectangle<float> sidebarBrandRect;
        juce::Rectangle<float> footerRect;

        NavigationTab currentTab = NavigationTab::Overview;
        AnalysisSnapshot lastSnapshot;
    };
}
