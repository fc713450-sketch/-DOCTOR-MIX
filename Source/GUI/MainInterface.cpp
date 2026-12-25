#include "MainInterface.h"
#include "../Utilities/ColorPalette.h"
#include <algorithm>
#include <cmath>

namespace DoctorMix
{
    // =========================================================================
    // AnalyzeCircleButton
    // =========================================================================
    AnalyzeCircleButton::AnalyzeCircleButton()
        : juce::Button ("ANALIZAR MEZCLA")
    {
        setMouseCursor (juce::MouseCursor::PointingHandCursor);
    }

    void AnalyzeCircleButton::setAnalyzing (bool active, float progress01)
    {
        analyzing = active;
        progress  = std::clamp (progress01, 0.0f, 1.0f);
        repaint();
    }

    void AnalyzeCircleButton::paintButton (juce::Graphics& g,
                                           bool isHover,
                                           bool isDown)
    {
        const auto bounds = getLocalBounds().toFloat();
        const float size = std::min (bounds.getWidth(), bounds.getHeight());
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float outerR = size * 0.46f;

        // Outer ambient gold halo glow
        juce::ColourGradient halo (Colors::kGoldGlow.withAlpha (analyzing ? 0.65f : (isHover ? 0.55f : 0.34f)),
                                   cx, cy,
                                   juce::Colours::transparentBlack,
                                   cx + outerR * 1.18f, cy, true);
        g.setGradientFill (halo);
        g.fillEllipse (cx - outerR * 1.18f, cy - outerR * 1.18f, outerR * 2.36f, outerR * 2.36f);

        // Outer metallic gold bevel ring
        const float ring1R = outerR;
        juce::ColourGradient bevel1 (Colors::kGoldBright, cx - ring1R * 0.6f, cy - ring1R * 0.7f,
                                     Colors::kGoldDeep,   cx + ring1R * 0.7f, cy + ring1R * 0.8f, false);
        bevel1.addColour (0.45, Colors::kGoldPrimary);
        bevel1.addColour (0.72, juce::Colour (0xFF3E2908));
        g.setGradientFill (bevel1);
        g.fillEllipse (cx - ring1R, cy - ring1R, ring1R * 2.0f, ring1R * 2.0f);

        // Dark recessed channel between rings
        const float chR = outerR * 0.89f;
        g.setColour (juce::Colour (0xFF0A0908));
        g.fillEllipse (cx - chR, cy - chR, chR * 2.0f, chR * 2.0f);

        // Animated progress arc inside the recessed channel
        if (analyzing || progress > 0.01f)
        {
            juce::Path arc;
            const float arcR = outerR * 0.945f;
            const float startA = -juce::MathConstants<float>::halfPi;
            const float endA = startA + progress * juce::MathConstants<float>::twoPi;
            arc.addCentredArc (cx, cy, arcR, arcR, 0.0f, startA, endA, true);
            g.setColour (analyzing ? Colors::kGoldBright : Colors::kStatusGood);
            g.strokePath (arc, juce::PathStrokeType (std::max (2.5f, outerR * 0.06f),
                                                     juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Inner dark glossy sphere
        const float innerR = outerR * 0.80f;
        juce::ColourGradient innerGrad (isDown ? juce::Colour (0xFF14110B) : (isHover ? juce::Colour (0xFF2D2719) : juce::Colour (0xFF23211E)),
                                        cx, cy - innerR * 0.7f,
                                        juce::Colour (0xFF060607),
                                        cx, cy + innerR, true);
        g.setGradientFill (innerGrad);
        g.fillEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

        // Inner crisp gold hairline ring
        juce::ColourGradient rim (Colors::kGoldBright, cx - innerR * 0.5f, cy - innerR * 0.8f,
                                  Colors::kGoldMid, cx + innerR * 0.6f, cy + innerR * 0.8f, false);
        g.setGradientFill (rim);
        g.drawEllipse (cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, std::max (1.4f, outerR * 0.032f));

        // Center glyph: Play triangle (idle/done) or Stop square (analyzing)
        juce::ColourGradient glyphGrad (Colors::kGoldBright, cx, cy - innerR * 0.45f,
                                        Colors::kGoldMid, cx, cy + innerR * 0.45f, false);
        g.setGradientFill (glyphGrad);

        if (analyzing)
        {
            const float sq = innerR * 0.56f;
            g.fillRoundedRectangle (cx - sq * 0.5f, cy - sq * 0.5f, sq, sq, sq * 0.14f);
        }
        else
        {
            const float triH = innerR * 0.78f;
            const float triW = triH * 0.88f;
            const float tx = cx + triW * 0.08f; // Optical center
            juce::Path tri;
            tri.addTriangle (tx - triW * 0.5f, cy - triH * 0.5f,
                             tx - triW * 0.5f, cy + triH * 0.5f,
                             tx + triW * 0.5f, cy);
            g.fillPath (tri);
        }
    }

    // =========================================================================
    // MainInterface
    // =========================================================================
    MainInterface::MainInterface()
    {
        setLookAndFeel (&customLnF);

        addAndMakeVisible (header);

        navTabs.onTabChanged = [this] (NavigationTab tab) { showTab (tab); };
        addAndMakeVisible (navTabs);

        analyzeButton.onClick = [this] {
            if (onAnalyzeClicked) onAnalyzeClicked();
        };
        addAndMakeVisible (analyzeButton);

        // Music Mode ComboBox (8 modes)
        for (int i = 0; i < static_cast<int> (MusicMode::Count); ++i)
            modeCombo.addItem (juce::String::fromUTF8 (getMusicModeName (static_cast<MusicMode> (i))), i + 1);
        modeCombo.setSelectedId (1, juce::dontSendNotification);
        modeCombo.onChange = [this] {
            const int idx = modeCombo.getSelectedId() - 1;
            if (idx >= 0 && idx < static_cast<int> (MusicMode::Count) && onModeChanged)
                onModeChanged (static_cast<MusicMode> (idx));
        };
        addAndMakeVisible (modeCombo);

        // Analysis Duration ComboBox
        for (int i = 0; i < static_cast<int> (AnalysisDuration::Count); ++i)
            durationCombo.addItem (juce::String::fromUTF8 (getDurationName (static_cast<AnalysisDuration> (i))), i + 1);
        durationCombo.setSelectedId (static_cast<int> (AnalysisDuration::Sec30) + 1, juce::dontSendNotification);
        durationCombo.onChange = [this] {
            const int idx = durationCombo.getSelectedId() - 1;
            if (idx >= 0 && idx < static_cast<int> (AnalysisDuration::Count) && onDurationChanged)
                onDurationChanged (static_cast<AnalysisDuration> (idx));
        };
        addAndMakeVisible (durationCombo);

        // Overview tab widgets
        addAndMakeVisible (overviewSpectrum);
        addAndMakeVisible (overviewMeter);
        addAndMakeVisible (vocalCard);
        addAndMakeVisible (bassCard);
        addAndMakeVisible (midCard);
        addAndMakeVisible (highCard);
        addAndMakeVisible (dynamicsCard);
        addAndMakeVisible (compressionCard);
        addAndMakeVisible (stereoCard);
        addAndMakeVisible (adviceCard);

        // Detail tab views
        reportView.onExportPdf  = [this] { if (onExportPdf)  onExportPdf(); };
        reportView.onExportText = [this] { if (onExportText) onExportText(); };

        addChildComponent (vocalView);
        addChildComponent (frequenciesView);
        addChildComponent (dynamicsView);
        addChildComponent (stereoView);
        addChildComponent (reportView);

        showTab (NavigationTab::Overview);
    }

    MainInterface::~MainInterface()
    {
        setLookAndFeel (nullptr);
    }

    void MainInterface::showTab (NavigationTab tab)
    {
        currentTab = tab;
        const bool isOverview = (tab == NavigationTab::Overview);

        overviewSpectrum.setVisible (isOverview);
        overviewMeter.setVisible    (isOverview);
        vocalCard.setVisible        (isOverview);
        bassCard.setVisible         (isOverview);
        midCard.setVisible          (isOverview);
        highCard.setVisible         (isOverview);
        dynamicsCard.setVisible     (isOverview);
        compressionCard.setVisible  (isOverview);
        stereoCard.setVisible       (isOverview);
        adviceCard.setVisible       (isOverview);

        vocalView.setVisible       (tab == NavigationTab::Vocal);
        frequenciesView.setVisible (tab == NavigationTab::Frequencies);
        dynamicsView.setVisible    (tab == NavigationTab::Dynamics);
        stereoView.setVisible      (tab == NavigationTab::Stereo);
        reportView.setVisible      (tab == NavigationTab::Report);

        repaint();
    }

    void MainInterface::setSelectedMode (MusicMode mode)
    {
        modeCombo.setSelectedId (static_cast<int> (mode) + 1, juce::dontSendNotification);
    }

    void MainInterface::setSelectedDuration (AnalysisDuration duration)
    {
        durationCombo.setSelectedId (static_cast<int> (duration) + 1, juce::dontSendNotification);
    }

    void MainInterface::setExportStatus (const juce::String& message, bool isError)
    {
        reportView.setExportStatus (message, isError);
    }

    void MainInterface::updateUI (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis)
    {
        lastSnapshot = snapshot;

        analyzeButton.setAnalyzing (snapshot.state == AnalysisState::Analyzing, snapshot.progress01);

        // Update Overview cards & visuals
        overviewSpectrum.updateFromSnapshot (snapshot);
        overviewMeter.updateFromSnapshot (snapshot);
        vocalCard.setDiagnosis       (diagnosis.vocalCard);
        bassCard.setDiagnosis        (diagnosis.bassCard);
        midCard.setDiagnosis         (diagnosis.midCard);
        highCard.setDiagnosis        (diagnosis.highCard);
        dynamicsCard.setDiagnosis    (diagnosis.dynamicsCard);
        compressionCard.setDiagnosis (diagnosis.compressionCard);
        stereoCard.setDiagnosis      (diagnosis.stereoCard);
        adviceCard.setAdvice         (diagnosis.adviceSummary, diagnosis.adviceAction);

        // Update secondary views (only repaint active view heavily, but keep Report/data synced)
        if (currentTab == NavigationTab::Vocal)
            vocalView.updateData (snapshot, diagnosis);
        else if (currentTab == NavigationTab::Frequencies)
            frequenciesView.updateData (snapshot, diagnosis);
        else if (currentTab == NavigationTab::Dynamics)
            dynamicsView.updateData (snapshot, diagnosis);
        else if (currentTab == NavigationTab::Stereo)
            stereoView.updateData (snapshot, diagnosis);
        else if (currentTab == NavigationTab::Report)
            reportView.updateData (snapshot, diagnosis);

        // Repaint sidebar progress/status strip cleanly
        repaint (statusAreaRect.toNearestInt().expanded (4));
    }

    void MainInterface::resized()
    {
        const int W = getWidth();
        const int H = getHeight();
        const int outerPad = std::clamp (static_cast<int> (W * 0.011f), 8, 16);
        const int gap = std::clamp (static_cast<int> (W * 0.009f), 7, 13);

        // 1. Header (~12% height)
        const int headerH = std::clamp (static_cast<int> (H * 0.122f), 74, 136);
        header.setBounds (0, 0, W, headerH);

        // 2. Footer (~5% height)
        const int footerH = std::clamp (static_cast<int> (H * 0.052f), 30, 50);
        footerRect = juce::Rectangle<float> (0.0f, static_cast<float> (H - footerH), static_cast<float> (W), static_cast<float> (footerH));

        // 3. Body region
        auto body = juce::Rectangle<int> (outerPad, headerH + outerPad,
                                          W - outerPad * 2, H - headerH - footerH - outerPad * 2);

        // 4. Left Sidebar (~18.5% width)
        const int sideW = std::clamp (static_cast<int> (body.getWidth() * 0.185f), 166, 260);
        auto side = body.removeFromLeft (sideW);
        sidebarRect = side.toFloat();

        const int sidePad = std::clamp (static_cast<int> (sideW * 0.09f), 12, 22);
        auto sideInner = side.reduced (sidePad, sidePad);

        // Reserve bottom brand crest inside sidebar
        const int brandH = std::clamp (static_cast<int> (sideInner.getHeight() * 0.19f), 84, 138);
        sidebarBrandRect = sideInner.removeFromBottom (brandH).toFloat();

        // Circular play button near top of sidebar
        const int btnDiam = std::clamp (static_cast<int> (sideInner.getWidth() * 0.88f), 96, 166);
        const int btnX = sideInner.getCentreX() - btnDiam / 2;
        const int btnY = sideInner.getY() + std::max (4, static_cast<int> (sideInner.getHeight() * 0.03f));
        analyzeButton.setBounds (btnX, btnY, btnDiam, btnDiam);
        sideInner.setTop (btnY + btnDiam + 4);

        // "ANALIZAR MEZCLA" label
        const int btnLabelH = std::clamp (static_cast<int> (H * 0.064f), 34, 58);
        buttonLabelRect = sideInner.removeFromTop (btnLabelH).toFloat();

        // Status text + slim progress bar
        const int statusH = std::clamp (static_cast<int> (H * 0.044f), 26, 38);
        statusAreaRect = sideInner.removeFromTop (statusH).toFloat();

        sideInner.removeFromTop (std::clamp (static_cast<int> (H * 0.015f), 8, 16));

        // Mode selector
        const int lblH = 20;
        const int comboH = std::clamp (static_cast<int> (H * 0.048f), 28, 42);
        modeLabelRect = sideInner.removeFromTop (lblH).toFloat();
        modeCombo.setBounds (sideInner.removeFromTop (comboH));

        sideInner.removeFromTop (std::clamp (static_cast<int> (H * 0.025f), 12, 26));

        // Duration selector
        durationLabelRect = sideInner.removeFromTop (lblH).toFloat();
        durationCombo.setBounds (sideInner.removeFromTop (comboH));

        // 5. Right Main Content Area
        body.removeFromLeft (gap);
        const int tabsH = std::clamp (static_cast<int> (body.getHeight() * 0.088f), 38, 60);
        navTabs.setBounds (body.removeFromTop (tabsH));
        body.removeFromTop (gap);

        // Detail views fill the entire main tab panel
        vocalView.setBounds       (body);
        frequenciesView.setBounds (body);
        dynamicsView.setBounds    (body);
        stereoView.setBounds      (body);
        reportView.setBounds      (body);

        // Overview tab exact proportions (Spectrum + Meter top row, 4+3 cards + Nuestro Consejo bottom row)
        auto topRow = body.removeFromTop (static_cast<int> (body.getHeight() * 0.50f));
        const int meterW = std::clamp (static_cast<int> (topRow.getWidth() * 0.175f), 124, 195);
        overviewMeter.setBounds (topRow.removeFromRight (meterW));
        topRow.removeFromRight (gap);
        overviewSpectrum.setBounds (topRow);

        body.removeFromTop (gap);
        auto bottomRow = body;
        const int adviceW = std::clamp (static_cast<int> (bottomRow.getWidth() * 0.235f), 185, 290);
        adviceCard.setBounds (bottomRow.removeFromRight (adviceW));
        bottomRow.removeFromRight (gap);

        // 2 card rows on bottom-left: 4 cards top, 3 cards bottom
        const int cardRow1H = (bottomRow.getHeight() - gap) / 2;
        auto cardRow1 = bottomRow.removeFromTop (cardRow1H);
        bottomRow.removeFromTop (gap);
        auto cardRow2 = bottomRow;

        const int w4 = (cardRow1.getWidth() - gap * 3) / 4;
        vocalCard.setBounds (cardRow1.removeFromLeft (w4)); cardRow1.removeFromLeft (gap);
        bassCard.setBounds  (cardRow1.removeFromLeft (w4)); cardRow1.removeFromLeft (gap);
        midCard.setBounds   (cardRow1.removeFromLeft (w4)); cardRow1.removeFromLeft (gap);
        highCard.setBounds  (cardRow1);

        const int w3 = (cardRow2.getWidth() - gap * 2) / 3;
        dynamicsCard.setBounds    (cardRow2.removeFromLeft (w3)); cardRow2.removeFromLeft (gap);
        compressionCard.setBounds (cardRow2.removeFromLeft (w3)); cardRow2.removeFromLeft (gap);
        stereoCard.setBounds      (cardRow2);
    }

    void MainInterface::paint (juce::Graphics& g)
    {
        const auto bounds = getLocalBounds().toFloat();

        // Outer metallic obsidian window shell
        juce::ColourGradient outerBg (juce::Colour (0xFF101115), 0.0f, 0.0f,
                                      Colors::kBgDeepest, 0.0f, bounds.getHeight(), false);
        g.setGradientFill (outerBg);
        g.fillAll();

        // Subtle metallic outer frame border
        g.setColour (Colors::kBorderOuter.withAlpha (0.75f));
        g.drawRoundedRectangle (bounds.reduced (1.0f), 8.0f, 1.5f);

        // Left sidebar metallic panel
        DoctorMixLookAndFeel::drawMetallicCard (g, sidebarRect, 10.0f, false, false);

        // "ANALIZAR MEZCLA" bold uppercase label
        g.setColour (Colors::kSilverBright);
        const float btnLblSize = std::clamp (buttonLabelRect.getHeight() * 0.42f, 14.0f, 21.0f);
        g.setFont (DoctorMixLookAndFeel::makeFont (btnLblSize, juce::Font::bold).withExtraKerningFactor (0.04f));
        g.drawFittedText (lastSnapshot.state == AnalysisState::Analyzing
                              ? juce::String ("DETENER\nAN\xC3\x81LISIS")
                              : juce::String ("ANALIZAR\nMEZCLA"),
                          buttonLabelRect.toNearestInt(), juce::Justification::centred, 2, 0.90f);

        // Slim progress bar + real-time analysis status text
        {
            const auto sr = statusAreaRect;
            juce::String statusText = "Listo para analizar";
            juce::Colour statusCol = Colors::kSilverMuted;

            if (lastSnapshot.state == AnalysisState::Analyzing)
            {
                if (lastSnapshot.targetSeconds > 0.0f)
                    statusText = "Analizando " + juce::String (lastSnapshot.elapsedSeconds, 1)
                               + " / " + juce::String (lastSnapshot.targetSeconds, 0) + " s";
                else
                    statusText = "Continuo: " + juce::String (lastSnapshot.elapsedSeconds, 1) + " s";
                statusCol = Colors::kGoldBright;
            }
            else if (lastSnapshot.state == AnalysisState::Completed)
            {
                statusText = juce::String::fromUTF8 ("An\xC3\xA1lisis completado");
                statusCol = Colors::kStatusGood;
            }
            else if (lastSnapshot.state == AnalysisState::InsufficientData)
            {
                statusText = juce::String::fromUTF8 ("An\xC3\xA1lisis insuficiente");
                statusCol = Colors::kStatusCritical;
            }

            const float barW = sr.getWidth() * 0.88f;
            const auto track = juce::Rectangle<float> (sr.getCentreX() - barW * 0.5f, sr.getY() + 4.0f, barW, 5.0f);
            g.setColour (Colors::kBgDeepest);
            g.fillRoundedRectangle (track, 2.5f);
            if (lastSnapshot.progress01 > 0.005f)
            {
                g.setColour (statusCol);
                g.fillRoundedRectangle (track.withWidth (std::max (5.0f, track.getWidth() * lastSnapshot.progress01)), 2.5f);
            }

            g.setColour (statusCol);
            g.setFont (DoctorMixLookAndFeel::makeFont (11.0f, juce::Font::bold));
            g.drawText (statusText,
                        juce::Rectangle<float> (sr.getX(), track.getBottom() + 3.0f, sr.getWidth(), 16.0f),
                        juce::Justification::centred, true);
        }

        // Divider above Modo de Análisis
        DoctorMixLookAndFeel::drawGoldDivider (g, sidebarRect.getX() + 14.0f, sidebarRect.getRight() - 14.0f,
                                               modeLabelRect.getY() - 8.0f, false);

        // ComboBox labels
        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (12.5f, juce::Font::plain));
        g.drawText (juce::String::fromUTF8 ("Modo de An\xC3\xA1lisis"), modeLabelRect, juce::Justification::centred, true);
        g.drawText (juce::String::fromUTF8 ("Tiempo de An\xC3\xA1lisis"), durationLabelRect, juce::Justification::centred, true);

        // Sidebar bottom brand crest: Crown + JL PRODUCIENDO + MÚSICA CON ALMA
        DoctorMixLookAndFeel::drawGoldDivider (g, sidebarRect.getX() + 14.0f, sidebarRect.getRight() - 14.0f,
                                               sidebarBrandRect.getY() + 2.0f, false);
        const float crownSz = std::clamp (sidebarBrandRect.getHeight() * 0.42f, 34.0f, 52.0f);
        DoctorMixLookAndFeel::drawIcon (g, VectorIcon::Crown,
                                        juce::Rectangle<float> (sidebarBrandRect.getCentreX() - crownSz * 0.55f,
                                                                sidebarBrandRect.getY() + 10.0f,
                                                                crownSz * 1.1f, crownSz),
                                        Colors::kGoldBright);

        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (sidebarBrandRect.getWidth() * 0.10f, 12.5f, 16.5f), juce::Font::bold).withExtraKerningFactor (0.04f));
        g.drawText (Brand::kManufacturer,
                    juce::Rectangle<float> (sidebarRect.getX() + 4.0f, sidebarBrandRect.getY() + crownSz + 12.0f,
                                            sidebarRect.getWidth() - 8.0f, 22.0f),
                    juce::Justification::centred, true);

        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (std::clamp (sidebarBrandRect.getWidth() * 0.068f, 9.0f, 11.5f), juce::Font::plain).withExtraKerningFactor (0.14f));
        g.drawText (juce::String::fromUTF8 (Brand::kSidebarTagline),
                    juce::Rectangle<float> (sidebarRect.getX() + 4.0f, sidebarBrandRect.getY() + crownSz + 33.0f,
                                            sidebarRect.getWidth() - 8.0f, 18.0f),
                    juce::Justification::centred, true);

        // Footer bar with centered slogan
        DoctorMixLookAndFeel::drawGoldDivider (g, 16.0f, bounds.getWidth() - 16.0f, footerRect.getY() + 1.0f, true);
        g.setColour (Colors::kSilverText);
        const float footFontSz = std::clamp (footerRect.getHeight() * 0.34f, 10.5f, 14.0f);
        g.setFont (DoctorMixLookAndFeel::makeFont (footFontSz, juce::Font::plain).withExtraKerningFactor (0.22f));
        g.drawText (juce::String::fromUTF8 (Brand::kFooterSlogan), footerRect, juce::Justification::centred, true);
    }
}
