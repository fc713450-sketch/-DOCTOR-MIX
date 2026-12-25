#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Constants.h"

namespace DoctorMix::Colors
{
    // Backgrounds & Surfaces
    inline const juce::Colour kBgDeepest        { 0xFF060608 };
    inline const juce::Colour kBgDark           { 0xFF0C0D10 };
    inline const juce::Colour kBgPanelTop       { 0xFF1A1C21 };
    inline const juce::Colour kBgPanelBottom    { 0xFF0A0B0E };
    inline const juce::Colour kBgCardTop        { 0xFF1C1E23 };
    inline const juce::Colour kBgCardBottom     { 0xFF0D0E11 };
    inline const juce::Colour kBgRecessed       { 0xFF08090B };
    inline const juce::Colour kBgTabInactiveTop { 0xFF26282E };
    inline const juce::Colour kBgTabInactiveBot { 0xFF121317 };
    inline const juce::Colour kBgTabActiveTop   { 0xFF3A2D12 };
    inline const juce::Colour kBgTabActiveBot   { 0xFF161208 };

    // Metallic Borders
    inline const juce::Colour kBorderOuter      { 0xFF686D78 };
    inline const juce::Colour kBorderMetalLight { 0xFF9EA4B0 };
    inline const juce::Colour kBorderMetalDark  { 0xFF34373E };
    inline const juce::Colour kBorderSubtle     { 0xFF2A2D34 };

    // Gold Accents (JL PRODUCIENDO signature)
    inline const juce::Colour kGoldBright       { 0xFFFFDE7A };
    inline const juce::Colour kGoldPrimary      { 0xFFE3B146 };
    inline const juce::Colour kGoldMid          { 0xFFC48F29 };
    inline const juce::Colour kGoldDeep         { 0xFF7A5314 };
    inline const juce::Colour kGoldGlow         { 0x55F2B830 };

    // Silver Typography
    inline const juce::Colour kSilverBright     { 0xFFF2F4F7 };
    inline const juce::Colour kSilverText       { 0xFFD4D8DF };
    inline const juce::Colour kSilverMuted      { 0xFF9399A6 };
    inline const juce::Colour kSilverDim        { 0xFF5D626E };

    // Spectrum Colors
    inline const juce::Colour kSpectrumCore     { 0xFFFFF0A8 };
    inline const juce::Colour kSpectrumLine     { 0xFFFFC13D };
    inline const juce::Colour kSpectrumGlow     { 0x66FFAA1D };
    inline const juce::Colour kSpectrumFillTop  { 0x77E89E20 };
    inline const juce::Colour kSpectrumFillBot  { 0x05201404 };
    inline const juce::Colour kGridLine         { 0x26FFFFFF };

    // Status & LED Meter Colors
    inline const juce::Colour kStatusGood       { 0xFF25DB5E };
    inline const juce::Colour kStatusGoodDark   { 0xFF0E6B2B };
    inline const juce::Colour kStatusWarning    { 0xFFF6A623 };
    inline const juce::Colour kStatusWarningDark{ 0xFF7A4B08 };
    inline const juce::Colour kStatusCritical   { 0xFFF26419 };
    inline const juce::Colour kStatusCritDark   { 0xFF7A240A };
    inline const juce::Colour kStatusNeutral    { 0xFF6B7280 };

    inline const juce::Colour kMeterGreen       { 0xFF1BD44E };
    inline const juce::Colour kMeterYellow      { 0xFFF2D024 };
    inline const juce::Colour kMeterOrange      { 0xFFF27B18 };
    inline const juce::Colour kMeterRed         { 0xFFEB3A24 };
    inline const juce::Colour kMeterOff         { 0xFF16191D };

    inline juce::Colour getStatusColour (StatusLevel level)
    {
        switch (level)
        {
            case StatusLevel::Good:     return kStatusGood;
            case StatusLevel::Warning:  return kStatusWarning;
            case StatusLevel::Critical: return kStatusCritical;
            case StatusLevel::Unknown:  break;
        }
        return kSilverMuted;
    }

    inline juce::Colour getStatusDarkColour (StatusLevel level)
    {
        switch (level)
        {
            case StatusLevel::Good:     return kStatusGoodDark;
            case StatusLevel::Warning:  return kStatusWarningDark;
            case StatusLevel::Critical: return kStatusCritDark;
            case StatusLevel::Unknown:  break;
        }
        return kBorderMetalDark;
    }
}
