#include "DetailViews.h"
#include "CustomLookAndFeel.h"
#include "../Utilities/ColorPalette.h"
#include "../Reports/ReportGenerator.h"
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace DoctorMix
{
    namespace
    {
        std::string fmt1 (float v, const char* unit = "")
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision (1) << v << unit;
            return oss.str();
        }
        std::string fmt2 (float v, const char* unit = "")
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision (2) << v << unit;
            return oss.str();
        }
    }

    // =========================================================================
    // VocalView
    // =========================================================================
    VocalView::VocalView()
    {
        vocalSpectrum.setTitleText (juce::String::fromUTF8 ("Monitor Mid / Side (Estimaci\xC3\xB3n Vocal)"));
        vocalSpectrum.setShowMidSide (true);

        addAndMakeVisible (centerCard);
        addAndMakeVisible (ratioCard);
        addAndMakeVisible (sibCard);
        addAndMakeVisible (mudCard);
        addAndMakeVisible (vocalSpectrum);
        addAndMakeVisible (vocalAdvice);
    }

    void VocalView::updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis)
    {
        vocalSpectrum.updateFromSnapshot (snapshot);
        summaryLine = juce::String::fromUTF8 (diagnosis.vocalSummary.c_str());

        if (! snapshot.hasValidData)
        {
            CardDiagnosis empty;
            empty.statusText = "Sin Datos";
            empty.detailText = "Requiere an\xC3\xA1lisis";
            empty.status = StatusLevel::Unknown;
            empty.meter01 = 0.0f;

            empty.title = "Presencia Central"; centerCard.setDiagnosis (empty);
            empty.title = "Rel. Mid / Side";   ratioCard.setDiagnosis (empty);
            empty.title = "Sibilancia 5-9 kHz"; sibCard.setDiagnosis (empty);
            empty.title = "Enmascaramiento";   mudCard.setDiagnosis (empty);
            vocalAdvice.setAdvice (diagnosis.adviceSummary, diagnosis.adviceAction);
            repaint();
            return;
        }

        const auto& v = snapshot.vocal;
        centerCard.setDiagnosis (diagnosis.vocalCard);

        CardDiagnosis cRatio;
        cRatio.title = "Rel. Mid / Side";
        cRatio.detailText = "300 Hz\xE2\x80\x93" "4 kHz: " + fmt1 (v.centerMidRatioDb, " dB");
        cRatio.meter01 = std::clamp ((v.centerMidRatioDb + 2.0f) / 14.0f, 0.1f, 0.95f);
        if (v.centerMidRatioDb < 1.0f)      { cRatio.statusText = "Difusa"; cRatio.status = StatusLevel::Warning; }
        else if (v.centerMidRatioDb > 12.0f){ cRatio.statusText = "Muy Central"; cRatio.status = StatusLevel::Good; }
        else                                { cRatio.statusText = "Definida"; cRatio.status = StatusLevel::Good; }
        ratioCard.setDiagnosis (cRatio);

        CardDiagnosis cSib;
        cSib.title = "Sibilancia 5-9 kHz";
        cSib.detailText = fmt1 (v.sibilanceRelDb, " dB vs banda vocal");
        cSib.meter01 = std::clamp ((v.sibilanceRelDb + 20.0f) / 18.0f, 0.1f, 0.95f);
        if (v.sibilanceRelDb > -6.0f)      { cSib.statusText = "Alta"; cSib.status = StatusLevel::Critical; }
        else if (v.sibilanceRelDb > -8.0f) { cSib.statusText = "Moderada"; cSib.status = StatusLevel::Warning; }
        else                               { cSib.statusText = "Controlada"; cSib.status = StatusLevel::Good; }
        sibCard.setDiagnosis (cSib);

        CardDiagnosis cMud;
        cMud.title = "Enmascaramiento";
        cMud.detailText = "200\xE2\x80\x93" "500 Hz: " + fmt1 (v.mudMaskingRelDb, " dB");
        cMud.meter01 = std::clamp ((v.mudMaskingRelDb + 6.0f) / 12.0f, 0.1f, 0.95f);
        if (v.mudMaskingRelDb > 3.5f)      { cMud.statusText = "Riesgo Alto"; cMud.status = StatusLevel::Critical; }
        else if (v.mudMaskingRelDb > 1.5f) { cMud.statusText = "Posible"; cMud.status = StatusLevel::Warning; }
        else                               { cMud.statusText = "Limpio"; cMud.status = StatusLevel::Good; }
        mudCard.setDiagnosis (cMud);

        vocalAdvice.setAdvice (
            "Estimaci\xC3\xB3n basada en energ\xC3\xAD" "a central (Mid) de una mezcla est\xC3\xA9reo. No sustituye separaci\xC3\xB3n vocal ni an\xC3\xA1lisis por pista individual.",
            diagnosis.vocalCard.status == StatusLevel::Good
                ? "Mant\xC3\xA9n el equilibrio actual y verifica la inteligibilidad en altavoces peque\xC3\xB1os."
                : "Revisa la presencia en 2\xE2\x80\x93" "4 kHz, automatiza el fader vocal o usa de-esser suave seg\xC3\xBAn sea necesario."
        );
        repaint();
    }

    void VocalView::resized()
    {
        auto area = getLocalBounds();
        const int gap = 10;
        const int bannerH = 26;
        area.removeFromTop (bannerH + 6);

        auto topRow = area.removeFromTop (static_cast<int> (area.getHeight() * 0.34f));
        const int cw = (topRow.getWidth() - gap * 3) / 4;
        centerCard.setBounds (topRow.removeFromLeft (cw)); topRow.removeFromLeft (gap);
        ratioCard.setBounds  (topRow.removeFromLeft (cw)); topRow.removeFromLeft (gap);
        sibCard.setBounds    (topRow.removeFromLeft (cw)); topRow.removeFromLeft (gap);
        mudCard.setBounds    (topRow);

        area.removeFromTop (gap);
        auto adviceArea = area.removeFromRight (std::max (200, static_cast<int> (area.getWidth() * 0.27f)));
        area.removeFromRight (gap);
        vocalSpectrum.setBounds (area);
        vocalAdvice.setBounds (adviceArea);
    }

    void VocalView::paint (juce::Graphics& g)
    {
        const auto banner = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (getWidth()), 26.0f);
        DoctorMixLookAndFeel::drawMetallicCard (g, banner, 6.0f, true, true);
        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (11.5f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("NOTA: An\xC3\xA1lisis vocal estimado desde se\xC3\xB1" "al est\xC3\xA9reo (curva dorada = Mid, azul = Side)."),
                    banner.reduced (10.0f, 0.0f), juce::Justification::centredLeft, true);
    }

    // =========================================================================
    // FrequenciesView
    // =========================================================================
    FrequenciesView::FrequenciesView()
    {
        addAndMakeVisible (fullSpectrum);
        toggleMSBtn.setClickingTogglesState (true);
        toggleMSBtn.onClick = [this] {
            fullSpectrum.setShowMidSide (toggleMSBtn.getToggleState());
            toggleMSBtn.setButtonText (toggleMSBtn.getToggleState() ? "Ocultar Mid / Side" : "Ver Mid / Side");
        };
        addAndMakeVisible (toggleMSBtn);
    }

    void FrequenciesView::updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis)
    {
        lastSnapshot = snapshot;
        lastDiagnosis = diagnosis;
        fullSpectrum.updateFromSnapshot (snapshot);
        repaint();
    }

    void FrequenciesView::resized()
    {
        auto area = getLocalBounds();
        const int gap = 10;
        auto specArea = area.removeFromTop (static_cast<int> (area.getHeight() * 0.56f));
        fullSpectrum.setBounds (specArea);
        toggleMSBtn.setBounds (specArea.getRight() - 150, specArea.getY() + 42, 138, 24);
        area.removeFromTop (gap);
    }

    void FrequenciesView::paint (juce::Graphics& g)
    {
        const float gap = 10.0f;
        const float topEnd = static_cast<float> (getHeight()) * 0.56f + gap;
        const auto bottom = juce::Rectangle<float> (0.0f, topEnd, static_cast<float> (getWidth()),
                                                    static_cast<float> (getHeight()) - topEnd);
        DoctorMixLookAndFeel::drawMetallicCard (g, bottom, 9.0f, false, false);

        const float pad = 14.0f;
        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (13.0f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("Balance Energ\xC3\xA9tico por Bandas  |  Modo: ")
                    + juce::String::fromUTF8 (getMusicModeName (lastDiagnosis.mode)),
                    juce::Rectangle<float> (pad, bottom.getY() + 8.0f, bottom.getWidth() * 0.65f, 20.0f),
                    juce::Justification::centredLeft, true);

        g.setColour (Colors::kSilverMuted);
        g.setFont (DoctorMixLookAndFeel::makeFont (11.5f, juce::Font::plain));
        juce::String rightInfo = lastSnapshot.hasValidData
            ? juce::String::fromUTF8 ("Centroide: ") + juce::String (lastSnapshot.bands.spectralCentroidHz, 0) + " Hz"
            : juce::String::fromUTF8 ("Sin datos suficientes");
        g.drawText (rightInfo,
                    juce::Rectangle<float> (bottom.getWidth() * 0.65f, bottom.getY() + 8.0f, bottom.getWidth() * 0.35f - pad, 20.0f),
                    juce::Justification::centredRight, true);

        const char* names[DSPConstants::kNumBands] = {
            "Sub\n20-60 Hz", "Graves\n60-120 Hz", "Med-Gr\n120-250 Hz",
            "Medios\n250-2k Hz", "Presencia\n2-6 kHz", "Agudos\n6-20 kHz"
        };

        const float colsTop = bottom.getY() + 34.0f;
        const float colsH = bottom.getHeight() - 46.0f;
        const float colW = (bottom.getWidth() - 2.0f * pad - gap * (DSPConstants::kNumBands - 1)) / DSPConstants::kNumBands;

        for (int i = 0; i < DSPConstants::kNumBands; ++i)
        {
            const float x = pad + i * (colW + gap);
            const auto colRect = juce::Rectangle<float> (x, colsTop, colW, colsH);
            DoctorMixLookAndFeel::drawMetallicCard (g, colRect, 6.0f, false, true);

            const float meterTop = colRect.getY() + 10.0f;
            const float meterH = std::max (20.0f, colRect.getHeight() - 62.0f);
            const float barW = std::min (34.0f, colW * 0.42f);
            const float barX = colRect.getCentreX() - barW * 0.5f;

            // Track (-28 dB to 0 dB relative)
            const auto track = juce::Rectangle<float> (barX, meterTop, barW, meterH);
            g.setColour (Colors::kBgDark);
            g.fillRoundedRectangle (track, 4.0f);

            const float loTarget = lastDiagnosis.targetLowRelDb[static_cast<size_t> (i)];
            const float hiTarget = lastDiagnosis.targetHighRelDb[static_cast<size_t> (i)];
            auto relToY = [&] (float relDb) {
                const float norm = std::clamp ((relDb + 26.0f) / 26.0f, 0.0f, 1.0f);
                return track.getBottom() - norm * track.getHeight();
            };

            // Target reference bracket (semi-transparent gold zone)
            const float ty1 = relToY (hiTarget);
            const float ty2 = relToY (loTarget);
            g.setColour (Colors::kGoldPrimary.withAlpha (0.20f));
            g.fillRect (track.getX() - 4.0f, ty1, track.getWidth() + 8.0f, std::max (4.0f, ty2 - ty1));
            g.setColour (Colors::kGoldBright.withAlpha (0.65f));
            g.drawHorizontalLine (static_cast<int> (ty1), track.getX() - 5.0f, track.getRight() + 5.0f);
            g.drawHorizontalLine (static_cast<int> (ty2), track.getX() - 5.0f, track.getRight() + 5.0f);

            juce::String valText = "--";
            if (lastSnapshot.hasValidData)
            {
                const float relDb = lastSnapshot.bands.bandRatioDb[static_cast<size_t> (i)];
                const float fillY = relToY (relDb);
                const bool inRange = (relDb >= loTarget && relDb <= hiTarget);
                const juce::Colour col = inRange ? Colors::kStatusGood : Colors::kStatusWarning;

                g.setColour (col);
                g.fillRoundedRectangle (track.getX() + 2.0f, fillY, track.getWidth() - 4.0f,
                                        std::max (3.0f, track.getBottom() - fillY), 3.0f);
                valText = juce::String (relDb, 1) + " dB";
            }

            g.setColour (Colors::kSilverBright);
            g.setFont (DoctorMixLookAndFeel::makeFont (10.5f, juce::Font::bold));
            g.drawText (valText, juce::Rectangle<float> (x, meterTop + meterH + 4.0f, colW, 16.0f),
                        juce::Justification::centred, true);

            g.setColour (Colors::kSilverMuted);
            g.setFont (DoctorMixLookAndFeel::makeFont (9.8f, juce::Font::plain));
            g.drawFittedText (names[i], juce::Rectangle<float> (x + 2.0f, meterTop + meterH + 20.0f, colW - 4.0f, 30.0f).toNearestInt(),
                              juce::Justification::centred, 2);
        }
    }

    // =========================================================================
    // DynamicsView
    // =========================================================================
    DynamicsView::DynamicsView()
    {
        addAndMakeVisible (peakCard);
        addAndMakeVisible (truePeakCard);
        addAndMakeVisible (rmsCard);
        addAndMakeVisible (lufsCard);
        addAndMakeVisible (crestCard);
        addAndMakeVisible (clipCard);
    }

    void DynamicsView::updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis)
    {
        lastSnapshot = snapshot;
        lastDiagnosis = diagnosis;

        if (! snapshot.hasValidData)
        {
            CardDiagnosis e;
            e.statusText = "--";
            e.detailText = "Sin datos";
            e.status = StatusLevel::Unknown;
            e.meter01 = 0.0f;
            e.title = "Pico M\xC3\xA1x."; peakCard.setDiagnosis (e);
            e.title = "True Peak (4x)"; truePeakCard.setDiagnosis (e);
            e.title = "RMS Combinado"; rmsCard.setDiagnosis (e);
            e.title = "LUFS Est. (K)"; lufsCard.setDiagnosis (e);
            e.title = "Factor Cresta"; crestCard.setDiagnosis (e);
            e.title = "Clipping"; clipCard.setDiagnosis (e);
            repaint();
            return;
        }

        const auto& lv = snapshot.levels;

        CardDiagnosis cPeak;
        cPeak.title = "Pico M\xC3\xA1x.";
        cPeak.statusText = fmt1 (lv.peakMaxDb, " dBFS");
        cPeak.detailText = "L: " + fmt1 (lv.peakLeftDb) + " | R: " + fmt1 (lv.peakRightDb);
        cPeak.status = (lv.peakMaxDb > -0.1f) ? StatusLevel::Critical : (lv.peakMaxDb > -0.5f ? StatusLevel::Warning : StatusLevel::Good);
        cPeak.meter01 = std::clamp ((lv.peakMaxDb + 36.0f) / 36.0f, 0.05f, 1.0f);
        peakCard.setDiagnosis (cPeak);

        CardDiagnosis cTP;
        cTP.title = "True Peak (4x)";
        cTP.statusText = fmt1 (lv.truePeakDb, " dBTP");
        cTP.detailText = "Sobremuestreo 4x";
        cTP.status = (lv.truePeakDb > 0.0f) ? StatusLevel::Critical : (lv.truePeakDb > -1.0f ? StatusLevel::Warning : StatusLevel::Good);
        cTP.meter01 = std::clamp ((lv.truePeakDb + 36.0f) / 36.0f, 0.05f, 1.0f);
        truePeakCard.setDiagnosis (cTP);

        CardDiagnosis cRms;
        cRms.title = "RMS Combinado";
        cRms.statusText = fmt1 (lv.rmsCombinedDb, " dBFS");
        cRms.detailText = "DR: " + fmt1 (lv.dynamicRangeDb, " dB");
        cRms.status = StatusLevel::Good;
        cRms.meter01 = std::clamp ((lv.rmsCombinedDb + 42.0f) / 42.0f, 0.05f, 1.0f);
        rmsCard.setDiagnosis (cRms);

        CardDiagnosis cLufs;
        cLufs.title = "LUFS Est. (K)";
        cLufs.statusText = fmt1 (lv.kWeightedLufsEst, " LUFS");
        cLufs.detailText = "Ponderaci\xC3\xB3n BS.1770";
        cLufs.status = (lv.kWeightedLufsEst > -7.5f) ? StatusLevel::Warning : StatusLevel::Good;
        cLufs.meter01 = std::clamp ((lv.kWeightedLufsEst + 36.0f) / 32.0f, 0.05f, 1.0f);
        lufsCard.setDiagnosis (cLufs);

        CardDiagnosis cCrest = diagnosis.compressionCard;
        cCrest.title = "Factor Cresta";
        cCrest.statusText = fmt1 (lv.crestFactorDb, " dB");
        cCrest.detailText = "Compresi\xC3\xB3n est.: " + fmt1 (lv.compressionEst01 * 100.0f, "%");
        crestCard.setDiagnosis (cCrest);

        CardDiagnosis cClip;
        cClip.title = "Clipping";
        cClip.statusText = lv.clippingDetected ? "Detectado" : "Limpio";
        cClip.detailText = std::to_string (lv.clippedSamples) + " muestras >= -0.004";
        cClip.status = lv.clippingDetected ? StatusLevel::Critical : StatusLevel::Good;
        cClip.meter01 = lv.clippingDetected ? 1.0f : 0.12f;
        clipCard.setDiagnosis (cClip);

        repaint();
    }

    void DynamicsView::resized()
    {
        auto area = getLocalBounds();
        const int gap = 10;
        const int cardRowH = static_cast<int> (area.getHeight() * 0.25f);

        auto row1 = area.removeFromTop (cardRowH);
        const int cw = (row1.getWidth() - gap * 2) / 3;
        peakCard.setBounds     (row1.removeFromLeft (cw)); row1.removeFromLeft (gap);
        truePeakCard.setBounds (row1.removeFromLeft (cw)); row1.removeFromLeft (gap);
        rmsCard.setBounds      (row1);

        area.removeFromTop (gap);
        auto row2 = area.removeFromTop (cardRowH);
        lufsCard.setBounds  (row2.removeFromLeft (cw)); row2.removeFromLeft (gap);
        crestCard.setBounds (row2.removeFromLeft (cw)); row2.removeFromLeft (gap);
        clipCard.setBounds  (row2);
    }

    void DynamicsView::paint (juce::Graphics& g)
    {
        const float gap = 10.0f;
        const float top = static_cast<float> (getHeight()) * 0.50f + gap * 2.0f;
        const auto panel = juce::Rectangle<float> (0.0f, top, static_cast<float> (getWidth()),
                                                   std::max (60.0f, static_cast<float> (getHeight()) - top));
        DoctorMixLookAndFeel::drawMetallicCard (g, panel, 9.0f, false, false);

        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (13.0f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("Historial Temporal: RMS (dorado) y Factor de Cresta (verde)"),
                    juce::Rectangle<float> (14.0f, panel.getY() + 8.0f, panel.getWidth() - 28.0f, 20.0f),
                    juce::Justification::centredLeft, true);

        const auto plot = panel.reduced (16.0f, 12.0f).withTrimmedTop (24.0f).withTrimmedBottom (6.0f);
        g.setColour (Colors::kBgDeepest.withAlpha (0.6f));
        g.fillRoundedRectangle (plot, 4.0f);

        const int count = lastSnapshot.historyWriteCount;
        if (count < 2)
        {
            g.setColour (Colors::kSilverMuted);
            g.setFont (DoctorMixLookAndFeel::makeFont (12.0f));
            g.drawText (juce::String::fromUTF8 ("Inicia un an\xC3\xA1lisis para registrar la evoluci\xC3\xB3n din\xC3\xA1mica..."),
                        plot, juce::Justification::centred, true);
            return;
        }

        juce::Path rmsPath, crestPath;
        for (int i = 0; i < count; ++i)
        {
            const float x = plot.getX() + (static_cast<float> (i) / static_cast<float> (std::max (1, count - 1))) * plot.getWidth();
            const float rmsNorm = std::clamp ((lastSnapshot.rmsHistoryDb[static_cast<size_t> (i)] + 60.0f) / 60.0f, 0.0f, 1.0f);
            const float crestNorm = std::clamp (lastSnapshot.crestHistoryDb[static_cast<size_t> (i)] / 24.0f, 0.0f, 1.0f);
            const float yr = plot.getBottom() - rmsNorm * plot.getHeight();
            const float yc = plot.getBottom() - crestNorm * plot.getHeight();
            if (i == 0) { rmsPath.startNewSubPath (x, yr); crestPath.startNewSubPath (x, yc); }
            else        { rmsPath.lineTo (x, yr);          crestPath.lineTo (x, yc); }
        }

        g.setColour (Colors::kGoldGlow);
        g.strokePath (rmsPath, juce::PathStrokeType (4.5f));
        g.setColour (Colors::kGoldBright);
        g.strokePath (rmsPath, juce::PathStrokeType (1.9f));

        g.setColour (Colors::kStatusGood.withAlpha (0.85f));
        g.strokePath (crestPath, juce::PathStrokeType (1.6f));
    }

    // =========================================================================
    // StereoView
    // =========================================================================
    StereoView::StereoView()
    {
        addAndMakeVisible (corrCard);
        addAndMakeVisible (widthCard);
        addAndMakeVisible (monoCard);
        addAndMakeVisible (balanceCard);
    }

    void StereoView::updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis)
    {
        lastSnapshot = snapshot;
        lastDiagnosis = diagnosis;

        if (! snapshot.hasValidData)
        {
            CardDiagnosis e;
            e.statusText = "--";
            e.detailText = "Sin datos";
            e.status = StatusLevel::Unknown;
            e.meter01 = 0.0f;
            e.title = "Correlaci\xC3\xB3n"; corrCard.setDiagnosis (e);
            e.title = "Anchura Est\xC3\xA9reo"; widthCard.setDiagnosis (e);
            e.title = "Compat. Mono"; monoCard.setDiagnosis (e);
            e.title = "Balance L / R"; balanceCard.setDiagnosis (e);
            repaint();
            return;
        }

        const auto& st = snapshot.stereo;

        CardDiagnosis cCorr;
        cCorr.title = "Correlaci\xC3\xB3n";
        cCorr.statusText = fmt2 (st.correlation);
        cCorr.detailText = "M\xC3\xADn: " + fmt2 (st.minCorrelation) + " | Riesgo: " + fmt1 (st.phaseRiskPct, "%");
        cCorr.status = (st.correlation < 0.0f) ? StatusLevel::Critical : (st.correlation < 0.25f ? StatusLevel::Warning : StatusLevel::Good);
        cCorr.meter01 = std::clamp ((st.correlation + 1.0f) * 0.5f, 0.05f, 1.0f);
        corrCard.setDiagnosis (cCorr);

        CardDiagnosis cWidth = diagnosis.stereoCard;
        cWidth.title = "Anchura Est\xC3\xA9reo";
        cWidth.statusText = fmt1 (st.widthPercent, " %");
        cWidth.detailText = "Mid: " + fmt1 (st.midEnergyDb) + " | Side: " + fmt1 (st.sideEnergyDb);
        widthCard.setDiagnosis (cWidth);

        CardDiagnosis cMono;
        cMono.title = "Compat. Mono";
        cMono.statusText = fmt1 (st.monoCompatDeltaDb, " dB");
        cMono.detailText = st.monoCompatDeltaDb < -4.0f ? "P\xC3\xA9rdida notable en mono" : "Buena suma a mono";
        cMono.status = (st.monoCompatDeltaDb < -5.5f) ? StatusLevel::Critical : (st.monoCompatDeltaDb < -4.0f ? StatusLevel::Warning : StatusLevel::Good);
        cMono.meter01 = std::clamp ((st.monoCompatDeltaDb + 8.0f) / 8.0f, 0.08f, 1.0f);
        monoCard.setDiagnosis (cMono);

        CardDiagnosis cBal;
        cBal.title = "Balance L / R";
        cBal.statusText = fmt2 (st.balanceDb, " dB");
        cBal.detailText = (std::fabs (st.balanceDb) < 0.3f) ? "Centrado" : (st.balanceDb > 0 ? "Inclina a Derecha (R)" : "Inclina a Izquierda (L)");
        cBal.status = (std::fabs (st.balanceDb) > 1.5f) ? StatusLevel::Warning : StatusLevel::Good;
        cBal.meter01 = std::clamp (0.5f + st.balanceDb / 6.0f, 0.05f, 0.95f);
        balanceCard.setDiagnosis (cBal);

        repaint();
    }

    void StereoView::resized()
    {
        auto area = getLocalBounds();
        const int gap = 10;
        const int scopeW = std::max (240, static_cast<int> (area.getWidth() * 0.45f));
        area.removeFromLeft (scopeW + gap);

        const int rowH = (area.getHeight() - gap * 2 - 64) / 2;
        const int cw = (area.getWidth() - gap) / 2;

        auto r1 = area.removeFromTop (rowH);
        corrCard.setBounds  (r1.removeFromLeft (cw)); r1.removeFromLeft (gap);
        widthCard.setBounds (r1);

        area.removeFromTop (gap);
        auto r2 = area.removeFromTop (rowH);
        monoCard.setBounds    (r2.removeFromLeft (cw)); r2.removeFromLeft (gap);
        balanceCard.setBounds (r2);
    }

    void StereoView::paint (juce::Graphics& g)
    {
        const float gap = 10.0f;
        const float scopeW = std::max (240.0f, static_cast<float> (getWidth()) * 0.45f);
        const auto scopePanel = juce::Rectangle<float> (0.0f, 0.0f, scopeW, static_cast<float> (getHeight()));
        DoctorMixLookAndFeel::drawMetallicCard (g, scopePanel, 9.0f, false, false);

        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (13.0f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("Vectorscopio / Goni\xC3\xB3metro"),
                    juce::Rectangle<float> (14.0f, 8.0f, scopeW - 28.0f, 22.0f),
                    juce::Justification::centredLeft, true);

        const float diam = std::min (scopeW - 44.0f, static_cast<float> (getHeight()) - 72.0f);
        const float cx = scopePanel.getCentreX();
        const float cy = scopePanel.getCentreY() + 10.0f;
        const float rad = std::max (40.0f, diam * 0.5f);

        // Dark circular radar background
        g.setColour (Colors::kBgDeepest);
        g.fillEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f);
        g.setColour (Colors::kBorderSubtle);
        g.drawEllipse (cx - rad, cy - rad, rad * 2.0f, rad * 2.0f, 1.2f);
        g.drawEllipse (cx - rad * 0.5f, cy - rad * 0.5f, rad, rad, 0.8f);

        // Axes: M (vertical), S (horizontal), L/R (diagonals)
        g.setColour (Colors::kGridLine);
        g.drawLine (cx, cy - rad, cx, cy + rad, 1.0f);
        g.drawLine (cx - rad, cy, cx + rad, cy, 1.0f);
        const float d = rad * 0.707f;
        g.drawLine (cx - d, cy - d, cx + d, cy + d, 0.8f);
        g.drawLine (cx + d, cy - d, cx - d, cy + d, 0.8f);

        g.setColour (Colors::kSilverMuted);
        g.setFont (DoctorMixLookAndFeel::makeFont (10.5f, juce::Font::bold));
        g.drawText ("M", juce::Rectangle<float> (cx - 10, cy - rad - 16, 20, 14), juce::Justification::centred, false);
        g.drawText ("L", juce::Rectangle<float> (cx - d - 16, cy - d - 12, 16, 14), juce::Justification::centred, false);
        g.drawText ("R", juce::Rectangle<float> (cx + d, cy - d - 12, 16, 14), juce::Justification::centred, false);
        g.drawText ("S", juce::Rectangle<float> (cx + rad + 2, cy - 7, 16, 14), juce::Justification::centred, false);

        // Lissajous trace rotated 45 deg so mono is vertical!
        const int n = lastSnapshot.scopeCount;
        if (n > 2)
        {
            juce::Path trace;
            for (int i = 0; i < n; ++i)
            {
                const float l = lastSnapshot.scopeL[static_cast<size_t> (i)];
                const float r = lastSnapshot.scopeR[static_cast<size_t> (i)];
                const float sx = std::clamp ((r - l) * 0.707f, -1.0f, 1.0f);
                const float sy = std::clamp ((l + r) * 0.707f, -1.0f, 1.0f);
                const float px = cx + sx * rad * 0.90f;
                const float py = cy - sy * rad * 0.90f;
                if (i == 0) trace.startNewSubPath (px, py);
                else        trace.lineTo (px, py);
            }
            g.setColour (Colors::kGoldGlow.withAlpha (0.35f));
            g.strokePath (trace, juce::PathStrokeType (3.0f));
            g.setColour (Colors::kGoldBright.withAlpha (0.85f));
            g.strokePath (trace, juce::PathStrokeType (1.1f));
        }

        // Bottom horizontal phase correlation meter on right side
        const float rx = scopeW + gap;
        const float rw = static_cast<float> (getWidth()) - rx;
        const auto corrBarPanel = juce::Rectangle<float> (rx, static_cast<float> (getHeight()) - 60.0f, rw, 60.0f);
        DoctorMixLookAndFeel::drawMetallicCard (g, corrBarPanel, 8.0f, false, false);

        const float corr = lastSnapshot.hasValidData ? lastSnapshot.stereo.correlation : lastSnapshot.liveCorrelation;
        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (11.0f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("Medidor de Correlaci\xC3\xB3n de Fase (-1  a  +1)"),
                    juce::Rectangle<float> (rx + 12.0f, corrBarPanel.getY() + 6.0f, rw - 24.0f, 16.0f),
                    juce::Justification::centredLeft, true);

        const auto track = juce::Rectangle<float> (rx + 16.0f, corrBarPanel.getY() + 28.0f, rw - 32.0f, 12.0f);
        juce::ColourGradient grad (Colors::kMeterRed, track.getTopLeft(),
                                   Colors::kMeterGreen, track.getTopRight(), false);
        grad.addColour (0.5, Colors::kMeterYellow);
        g.setGradientFill (grad);
        g.fillRoundedRectangle (track, 4.0f);

        const float norm = std::clamp ((corr + 1.0f) * 0.5f, 0.0f, 1.0f);
        const float markerX = track.getX() + norm * track.getWidth();
        g.setColour (juce::Colours::white);
        g.fillRoundedRectangle (markerX - 2.5f, track.getY() - 3.0f, 5.0f, track.getHeight() + 6.0f, 2.0f);
    }

    // =========================================================================
    // ReportView
    // =========================================================================
    ReportView::ReportView()
    {
        reportPreview.setMultiLine (true);
        reportPreview.setReadOnly (true);
        reportPreview.setScrollbarsShown (true);
        reportPreview.setFont (juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 12.0f, juce::Font::plain)));
        reportPreview.setColour (juce::TextEditor::backgroundColourId, Colors::kBgDeepest);
        reportPreview.setColour (juce::TextEditor::textColourId, Colors::kSilverText);
        reportPreview.setColour (juce::TextEditor::outlineColourId, Colors::kBorderMetalDark);
        addAndMakeVisible (reportPreview);

        exportPdfBtn.getProperties().set ("goldStyle", true);
        exportPdfBtn.onClick = [this] { if (onExportPdf) onExportPdf(); };
        addAndMakeVisible (exportPdfBtn);

        exportTxtBtn.onClick = [this] { if (onExportText) onExportText(); };
        addAndMakeVisible (exportTxtBtn);
    }

    void ReportView::updateData (const AnalysisSnapshot& snapshot, const MixDiagnosisResult& diagnosis)
    {
        lastDiagnosis = diagnosis;
        const std::string text = ReportGenerator::buildPlainTextReport (snapshot, diagnosis);
        const auto jText = juce::String::fromUTF8 (text.c_str());
        if (reportPreview.getText() != jText)
        {
            reportPreview.setText (jText, false);
            reportPreview.moveCaretToTop (false);
        }
        repaint();
    }

    void ReportView::setExportStatus (const juce::String& msg, bool isError)
    {
        statusMessage = msg;
        statusIsError = isError;
        repaint();
    }

    void ReportView::resized()
    {
        auto area = getLocalBounds();
        const int headerH = 54;
        auto header = area.removeFromTop (headerH);

        exportPdfBtn.setBounds (header.getRight() - 186, header.getY() + 11, 174, 32);
        exportTxtBtn.setBounds (header.getRight() - 310, header.getY() + 11, 114, 32);

        area.removeFromTop (8);
        area.removeFromBottom (statusMessage.isNotEmpty() ? 22 : 4);
        reportPreview.setBounds (area.reduced (2, 2));
    }

    void ReportView::paint (juce::Graphics& g)
    {
        const auto header = juce::Rectangle<float> (0.0f, 0.0f, static_cast<float> (getWidth()), 54.0f);
        DoctorMixLookAndFeel::drawMetallicCard (g, header, 8.0f, true, false);

        // Score badge on left
        const juce::String scoreStr = lastDiagnosis.hasValidAnalysis
            ? (juce::String (lastDiagnosis.overallScore) + "/100")
            : "--/100";
        const juce::Colour scoreCol = ! lastDiagnosis.hasValidAnalysis
            ? Colors::kSilverMuted
            : (lastDiagnosis.overallScore >= 75 ? Colors::kStatusGood : (lastDiagnosis.overallScore >= 55 ? Colors::kStatusWarning : Colors::kStatusCritical));

        g.setColour (scoreCol);
        g.setFont (DoctorMixLookAndFeel::makeFont (20.0f, juce::Font::bold));
        g.drawText (scoreStr, juce::Rectangle<float> (14.0f, 6.0f, 86.0f, 42.0f), juce::Justification::centredLeft, false);

        g.setColour (Colors::kGoldBright);
        g.setFont (DoctorMixLookAndFeel::makeFont (13.0f, juce::Font::bold));
        g.drawText (juce::String::fromUTF8 ("Informe T\xC3\xA9" "cnico de Mezcla"),
                    juce::Rectangle<float> (102.0f, 9.0f, 260.0f, 18.0f), juce::Justification::centredLeft, true);

        g.setColour (Colors::kSilverText);
        g.setFont (DoctorMixLookAndFeel::makeFont (11.5f, juce::Font::plain));
        g.drawText (juce::String::fromUTF8 (lastDiagnosis.overallVerdict.c_str()),
                    juce::Rectangle<float> (102.0f, 27.0f, 260.0f, 18.0f), juce::Justification::centredLeft, true);

        if (statusMessage.isNotEmpty())
        {
            g.setColour (statusIsError ? Colors::kStatusCritical : Colors::kStatusGood);
            g.setFont (DoctorMixLookAndFeel::makeFont (11.0f, juce::Font::bold));
            g.drawText (statusMessage,
                        juce::Rectangle<float> (4.0f, static_cast<float> (getHeight()) - 18.0f,
                                                static_cast<float> (getWidth()) - 8.0f, 16.0f),
                        juce::Justification::centredLeft, true);
        }
    }
}
