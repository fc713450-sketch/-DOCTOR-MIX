#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "../Utilities/Constants.h"

namespace DoctorMix
{
    class MeterComponent : public juce::Component
    {
    public:
        MeterComponent() = default;

        void updateFromSnapshot (const AnalysisSnapshot& snapshot);
        void paint (juce::Graphics& g) override;

    private:
        void drawBar (juce::Graphics& g, juce::Rectangle<float> col, float levelDb, float holdDb) const;

        float leftDb       = -120.0f;
        float rightDb      = -120.0f;
        float holdLeftDb   = -120.0f;
        float holdRightDb  = -120.0f;
        float readoutDb    = -120.0f;
        bool  clippingFlag = false;
    };
}
