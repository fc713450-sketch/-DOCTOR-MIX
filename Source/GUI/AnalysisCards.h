#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Utilities/Constants.h"
#include "CustomLookAndFeel.h"

namespace DoctorMix
{
    class DiagnosticCard : public juce::Component
    {
    public:
        DiagnosticCard (VectorIcon icon, const juce::String& defaultTitle);

        void setDiagnosis (const CardDiagnosis& d);
        void paint (juce::Graphics& g) override;

    private:
        VectorIcon    cardIcon;
        CardDiagnosis diagnosis;
    };

    class AdviceCard : public juce::Component
    {
    public:
        AdviceCard() = default;

        void setAdvice (const std::string& summary, const std::string& action);
        void paint (juce::Graphics& g) override;

    private:
        juce::String summaryText = juce::String::fromUTF8 ("Presiona ANALIZAR MEZCLA mientras reproduces tu pista en FL Studio para obtener recomendaciones reales.");
        juce::String actionText  = juce::String::fromUTF8 ("Selecciona el modo musical y la duraci\xC3\xB3n antes de iniciar.");
    };
}
