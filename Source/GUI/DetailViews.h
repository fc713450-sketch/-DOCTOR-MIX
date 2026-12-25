#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "../Utilities/Constants.h"
#include "AnalysisCards.h"
#include "SpectrumComponent.h"

namespace DoctorMix
{
    // -------------------------------------------------------------------------
    class VocalView : public juce::Component
    {
    public:
        VocalView();
        void updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis);
        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        DiagnosticCard centerCard  { VectorIcon::Microphone, "Presencia Central" };
        DiagnosticCard ratioCard   { VectorIcon::StereoCircles, "Rel. Mid / Side" };
        DiagnosticCard sibCard     { VectorIcon::SunHighs, "Sibilancia 5-9 kHz" };
        DiagnosticCard mudCard     { VectorIcon::BassClef, "Enmascaramiento" };
        SpectrumComponent vocalSpectrum { false };
        AdviceCard vocalAdvice;
        juce::String summaryLine;
    };

    // -------------------------------------------------------------------------
    class FrequenciesView : public juce::Component
    {
    public:
        FrequenciesView();
        void updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis);
        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        SpectrumComponent fullSpectrum { true };
        juce::TextButton toggleMSBtn { "Ver Mid / Side" };
        AnalysisSnapshot lastSnapshot;
        MixDiagnosisResult lastDiagnosis;
    };

    // -------------------------------------------------------------------------
    class DynamicsView : public juce::Component
    {
    public:
        DynamicsView();
        void updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis);
        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        DiagnosticCard peakCard     { VectorIcon::PulseLine, "Pico M\xC3\xA1x." };
        DiagnosticCard truePeakCard { VectorIcon::PulseLine, "True Peak (4x)" };
        DiagnosticCard rmsCard      { VectorIcon::Waveform, "RMS Combinado" };
        DiagnosticCard lufsCard     { VectorIcon::Waveform, "LUFS Est. (K)" };
        DiagnosticCard crestCard    { VectorIcon::CompressionDiscs, "Factor Cresta" };
        DiagnosticCard clipCard     { VectorIcon::SunHighs, "Clipping" };

        AnalysisSnapshot lastSnapshot;
        MixDiagnosisResult lastDiagnosis;
    };

    // -------------------------------------------------------------------------
    class StereoView : public juce::Component
    {
    public:
        StereoView();
        void updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis);
        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        DiagnosticCard corrCard    { VectorIcon::StereoCircles, "Correlaci\xC3\xB3n" };
        DiagnosticCard widthCard   { VectorIcon::StereoCircles, "Anchura Est\xC3\xA9reo" };
        DiagnosticCard monoCard    { VectorIcon::Waveform, "Compat. Mono" };
        DiagnosticCard balanceCard { VectorIcon::BarChart, "Balance L / R" };
        AnalysisSnapshot lastSnapshot;
        MixDiagnosisResult lastDiagnosis;
    };

    // -------------------------------------------------------------------------
    class ReportView : public juce::Component
    {
    public:
        ReportView();
        void updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis);
        void setExportStatus (const juce::String& msg, bool isError = false);

        std::function<void()> onExportPdf;
        std::function<void()> onExportText;

        void paint (juce::Graphics& g) override;
        void resized() override;

    private:
        juce::TextEditor reportPreview;
        juce::TextButton exportPdfBtn { "Exportar Informe PDF" };
        juce::TextButton exportTxtBtn { "Exportar TXT" };
        juce::String statusMessage;
        bool statusIsError = false;
        MixDiagnosisResult lastDiagnosis;
    };
}
