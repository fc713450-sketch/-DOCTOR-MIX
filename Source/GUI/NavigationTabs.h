#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <functional>
#include "../Utilities/Constants.h"
#include "CustomLookAndFeel.h"

namespace DoctorMix
{
    class NavigationTabs : public juce::Component
    {
    public:
        NavigationTabs();

        void setActiveTab (NavigationTab tab);
        NavigationTab getActiveTab() const noexcept { return activeTab; }

        std::function<void (NavigationTab)> onTabChanged;

        void paint (juce::Graphics& g) override;
        void resized() override;
        void mouseMove (const juce::MouseEvent& e) override;
        void mouseExit (const juce::MouseEvent& e) override;
        void mouseDown (const juce::MouseEvent& e) override;

    private:
        struct TabMeta
        {
            NavigationTab tab;
            const char* label;
            VectorIcon icon;
        };

        int getTabIndexAt (juce::Point<int> pos) const;

        static constexpr int kNumTabs = static_cast<int> (NavigationTab::Count);
        std::array<TabMeta, kNumTabs> tabs;
        std::array<juce::Rectangle<float>, kNumTabs> tabRects;

        NavigationTab activeTab = NavigationTab::Overview;
        int hoverIndex = -1;
    };
}
