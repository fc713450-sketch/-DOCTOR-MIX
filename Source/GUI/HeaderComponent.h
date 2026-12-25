#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "CustomLookAndFeel.h"

namespace DoctorMix
{
    class HeaderComponent : public juce::Component
    {
    public:
        HeaderComponent() = default;
        void paint (juce::Graphics& g) override;

    private:
        void drawJLLogo (juce::Graphics& g, juce::Rectangle<float> area);
    };
}
