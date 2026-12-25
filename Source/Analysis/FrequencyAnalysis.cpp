#include "FrequencyAnalysis.h"
#include <algorithm>
#include <sstream>
#include <iomanip>

namespace DoctorMix
{
    namespace
    {
        std::string fmtDb (float v)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision (1) << v << " dB";
            return oss.str();
        }
    }

    ModeTargetProfile FrequencyAnalysis::getProfileForMode (MusicMode mode)
    {
        ModeTargetProfile p;
        p.mode = mode;

        // Default balanced reference (General)
        // Bands: Sub(20-60), Bass(60-120), LowMid(120-250), Mid(250-2k), Pres(2k-6k), High(6k-20k)
        p.bandLowDb  = { -13.0f, -10.5f, -11.5f,  -8.5f, -13.5f, -18.5f };
        p.bandHighDb = {  -4.5f,  -3.5f,  -4.5f,  -1.8f,  -5.5f,  -8.5f };
        p.bassMinRelDb = -7.5f; p.bassMaxRelDb = -1.8f;
        p.midMinRelDb  = -7.0f; p.midMaxRelDb  = -1.5f;
        p.highMinRelDb = -19.5f; p.highMaxRelDb = -9.5f;
        p.drMinDb = 7.5f; p.drMaxDb = 15.0f;
        p.crestMinDb = 7.0f; p.crestMaxDb = 15.5f;
        p.widthMinPct = 40.0f; p.widthMaxPct = 105.0f;
        p.vocalBandMinDb = -9.5f; p.vocalBandMaxDb = -2.5f;
        p.vocalMidRatioMin = 2.0f;

        switch (mode)
        {
            case MusicMode::SalsaUrbana:
                p.bandLowDb  = { -11.5f,  -9.0f, -11.0f,  -8.2f, -12.5f, -17.5f };
                p.bandHighDb = {  -3.5f,  -2.8f,  -4.2f,  -1.6f,  -5.0f,  -8.0f };
                p.bassMinRelDb = -6.8f; p.bassMaxRelDb = -1.5f;
                p.midMinRelDb  = -6.8f; p.midMaxRelDb  = -1.4f;
                p.highMinRelDb = -18.5f; p.highMaxRelDb = -9.0f;
                p.drMinDb = 7.5f; p.drMaxDb = 13.5f;
                p.crestMinDb = 6.8f; p.crestMaxDb = 14.0f;
                p.widthMinPct = 45.0f; p.widthMaxPct = 108.0f;
                p.vocalBandMinDb = -9.0f; p.vocalBandMaxDb = -2.5f;
                break;

            case MusicMode::SalsaClasica:
                p.bandLowDb  = { -16.0f, -11.0f, -10.5f,  -7.5f, -12.0f, -18.5f };
                p.bandHighDb = {  -7.0f,  -4.2f,  -3.8f,  -1.2f,  -4.8f,  -9.0f };
                p.bassMinRelDb = -9.0f; p.bassMaxRelDb = -2.8f;
                p.midMinRelDb  = -6.0f; p.midMaxRelDb  = -1.0f;
                p.highMinRelDb = -20.5f; p.highMaxRelDb = -10.0f;
                p.drMinDb = 9.5f; p.drMaxDb = 17.0f;
                p.crestMinDb = 9.0f; p.crestMaxDb = 17.5f;
                p.widthMinPct = 45.0f; p.widthMaxPct = 105.0f;
                p.vocalBandMinDb = -8.5f; p.vocalBandMaxDb = -2.0f;
                break;

            case MusicMode::Reggaeton:
                p.bandLowDb  = {  -9.5f,  -8.5f, -12.5f,  -9.5f, -13.5f, -18.0f };
                p.bandHighDb = {  -2.0f,  -2.2f,  -4.8f,  -2.2f,  -5.5f,  -8.5f };
                p.bassMinRelDb = -5.8f; p.bassMaxRelDb = -0.8f;
                p.midMinRelDb  = -8.2f; p.midMaxRelDb  = -2.0f;
                p.highMinRelDb = -18.5f; p.highMaxRelDb = -8.8f;
                p.drMinDb = 5.5f; p.drMaxDb = 11.5f;
                p.crestMinDb = 5.2f; p.crestMaxDb = 12.0f;
                p.widthMinPct = 35.0f; p.widthMaxPct = 100.0f;
                p.vocalBandMinDb = -9.8f; p.vocalBandMaxDb = -2.8f;
                break;

            case MusicMode::Afrobeat:
                p.bandLowDb  = { -11.0f,  -9.2f, -11.5f,  -8.8f, -13.0f, -17.5f };
                p.bandHighDb = {  -3.2f,  -2.8f,  -4.5f,  -1.8f,  -5.2f,  -8.2f };
                p.bassMinRelDb = -6.8f; p.bassMaxRelDb = -1.4f;
                p.midMinRelDb  = -7.4f; p.midMaxRelDb  = -1.8f;
                p.highMinRelDb = -18.5f; p.highMaxRelDb = -8.8f;
                p.drMinDb = 7.0f; p.drMaxDb = 13.0f;
                p.crestMinDb = 6.5f; p.crestMaxDb = 13.5f;
                p.widthMinPct = 45.0f; p.widthMaxPct = 108.0f;
                break;

            case MusicMode::Trap:
                p.bandLowDb  = {  -8.0f,  -9.5f, -14.0f, -10.5f, -14.0f, -17.5f };
                p.bandHighDb = {  -1.4f,  -2.5f,  -5.5f,  -2.5f,  -5.5f,  -8.0f };
                p.bassMinRelDb = -5.2f; p.bassMaxRelDb = -0.6f;
                p.midMinRelDb  = -9.2f; p.midMaxRelDb  = -2.4f;
                p.highMinRelDb = -18.0f; p.highMaxRelDb = -8.0f;
                p.drMinDb = 5.0f; p.drMaxDb = 11.0f;
                p.crestMinDb = 5.0f; p.crestMaxDb = 11.5f;
                p.widthMinPct = 35.0f; p.widthMaxPct = 105.0f;
                p.vocalBandMinDb = -10.5f; p.vocalBandMaxDb = -3.0f;
                break;

            case MusicMode::Detroit:
                p.bandLowDb  = {  -8.8f,  -8.5f, -13.0f,  -9.5f, -12.5f, -17.0f };
                p.bandHighDb = {  -1.8f,  -2.2f,  -4.8f,  -1.8f,  -4.5f,  -7.8f };
                p.bassMinRelDb = -5.6f; p.bassMaxRelDb = -0.8f;
                p.midMinRelDb  = -8.5f; p.midMaxRelDb  = -1.8f;
                p.highMinRelDb = -17.8f; p.highMaxRelDb = -7.8f;
                p.drMinDb = 5.0f; p.drMaxDb = 11.0f;
                p.crestMinDb = 5.0f; p.crestMaxDb = 11.5f;
                p.widthMinPct = 32.0f; p.widthMaxPct = 100.0f;
                p.vocalBandMinDb = -10.2f; p.vocalBandMaxDb = -2.8f;
                break;

            case MusicMode::Pop:
                p.bandLowDb  = { -11.5f,  -9.5f, -11.5f,  -8.2f, -12.5f, -17.0f };
                p.bandHighDb = {  -3.5f,  -3.0f,  -4.5f,  -1.5f,  -4.8f,  -7.8f };
                p.bassMinRelDb = -7.0f; p.bassMaxRelDb = -1.6f;
                p.midMinRelDb  = -6.8f; p.midMaxRelDb  = -1.5f;
                p.highMinRelDb = -18.0f; p.highMaxRelDb = -8.2f;
                p.drMinDb = 6.5f; p.drMaxDb = 12.0f;
                p.crestMinDb = 6.0f; p.crestMaxDb = 12.5f;
                p.widthMinPct = 45.0f; p.widthMaxPct = 110.0f;
                p.vocalBandMinDb = -8.8f; p.vocalBandMaxDb = -2.2f;
                break;

            case MusicMode::General:
            case MusicMode::Count:
                break;
        }

        return p;
    }

    void FrequencyAnalysis::evaluate (const AnalysisSnapshot& snapshot,
                                      const ModeTargetProfile& profile,
                                      MixDiagnosisResult& out)
    {
        out.targetLowRelDb  = profile.bandLowDb;
        out.targetHighRelDb = profile.bandHighDb;

        const BandMetrics& b = snapshot.bands;
        const float totalRef = snapshot.levels.rmsCombinedDb;

        const float bassRel   = b.bassEnergyDb - totalRef;
        const float lowMidRel = b.lowMidEnergyDb - totalRef;
        const float midRel    = b.midEnergyDb - totalRef;
        const float highRel   = b.highEnergyDb - totalRef;

        // 1. Bass card (20 - 120 Hz)
        out.bassCard.title = "Graves";
        out.bassCard.detailText = "Rango: 20 \xE2\x80\x93 120 Hz";
        {
            const float center = 0.5f * (profile.bassMinRelDb + profile.bassMaxRelDb);
            out.bassCard.meter01 = std::clamp (0.5f + (bassRel - center) / 10.0f, 0.12f, 0.96f);

            if (bassRel > profile.bassMaxRelDb + 2.5f)
            {
                out.bassCard.statusText = "Exceso";
                out.bassCard.status = StatusLevel::Critical;
                out.detectedIssues.push_back ("Posible exceso pronunciado de graves (20\xE2\x80\x93" "120 Hz: " + fmtDb (bassRel) + " rel.).");
            }
            else if (bassRel > profile.bassMaxRelDb)
            {
                out.bassCard.statusText = "Algo Alto";
                out.bassCard.status = StatusLevel::Warning;
                out.detectedIssues.push_back ("Posible acumulaci\xC3\xB3n leve de graves (20\xE2\x80\x93" "120 Hz: " + fmtDb (bassRel) + " rel.).");
            }
            else if (bassRel < profile.bassMinRelDb - 2.5f)
            {
                out.bassCard.statusText = "Deficiencia";
                out.bassCard.status = StatusLevel::Critical;
                out.detectedIssues.push_back ("Posible falta de peso en graves (20\xE2\x80\x93" "120 Hz: " + fmtDb (bassRel) + " rel.).");
            }
            else if (bassRel < profile.bassMinRelDb)
            {
                out.bassCard.statusText = "Liger. Bajo";
                out.bassCard.status = StatusLevel::Warning;
                out.detectedIssues.push_back ("Los graves est\xC3\xA1n ligeramente por debajo del rango habitual para " + std::string (getMusicModeName (profile.mode)) + ".");
            }
            else
            {
                out.bassCard.statusText = "Correcto";
                out.bassCard.status = StatusLevel::Good;
                out.strengths.push_back ("Energ\xC3\xAD" "a de graves bien equilibrada para " + std::string (getMusicModeName (profile.mode)) + ".");
            }
        }

        // 2. Mid card (250 Hz - 4 kHz)
        out.midCard.title = "Medios";
        out.midCard.detailText = "Rango: 250 Hz \xE2\x80\x93 4 kHz";
        {
            const float center = 0.5f * (profile.midMinRelDb + profile.midMaxRelDb);
            out.midCard.meter01 = std::clamp (0.5f + (midRel - center) / 10.0f, 0.12f, 0.96f);

            if (midRel > profile.midMaxRelDb + 2.5f)
            {
                out.midCard.statusText = "Acumulaci\xC3\xB3n";
                out.midCard.status = StatusLevel::Critical;
                out.detectedIssues.push_back ("Posible acumulaci\xC3\xB3n de medios (250 Hz\xE2\x80\x93" "4 kHz: " + fmtDb (midRel) + " rel.).");
            }
            else if (midRel > profile.midMaxRelDb)
            {
                out.midCard.statusText = "Algo Alto";
                out.midCard.status = StatusLevel::Warning;
                out.detectedIssues.push_back ("Presencia media ligeramente elevada; podr\xC3\xAD" "a generar dureza o fatiga.");
            }
            else if (midRel < profile.midMinRelDb - 2.0f)
            {
                out.midCard.statusText = "Falta Cuerpo";
                out.midCard.status = StatusLevel::Warning;
                out.detectedIssues.push_back ("Posible hundimiento en medios; la mezcla puede sonar hueca o falta de claridad.");
            }
            else
            {
                out.midCard.statusText = "Correcto";
                out.midCard.status = StatusLevel::Good;
                out.strengths.push_back ("Rango medio limpio y consistente para el modo seleccionado.");
            }
        }

        // Check low-mid mudiness separately
        if (lowMidRel > profile.bandHighDb[2] + 1.5f)
            out.detectedIssues.push_back ("Posible acumulaci\xC3\xB3n en medios-graves (120\xE2\x80\x93" "250 Hz) que puede restar claridad.");

        // 3. High card (8 kHz - 20 kHz)
        out.highCard.title = "Agudos";
        out.highCard.detailText = "Rango: 8 kHz \xE2\x80\x93 20 kHz";
        {
            const float center = 0.5f * (profile.highMinRelDb + profile.highMaxRelDb);
            out.highCard.meter01 = std::clamp (0.5f + (highRel - center) / 12.0f, 0.12f, 0.96f);

            if (highRel > profile.highMaxRelDb + 2.5f)
            {
                out.highCard.statusText = "Exceso Brillo";
                out.highCard.status = StatusLevel::Critical;
                out.detectedIssues.push_back ("Exceso notable de agudos (8\xE2\x80\x93" "20 kHz: " + fmtDb (highRel) + " rel.).");
            }
            else if (highRel > profile.highMaxRelDb)
            {
                out.highCard.statusText = "Posible Exceso";
                out.highCard.status = StatusLevel::Warning;
                out.detectedIssues.push_back ("Posible exceso de brillo en los agudos (8\xE2\x80\x93" "20 kHz).");
            }
            else if (highRel < profile.highMinRelDb - 2.5f)
            {
                out.highCard.statusText = "Oscura";
                out.highCard.status = StatusLevel::Warning;
                out.detectedIssues.push_back ("Falta de aire/claridad en agudos (8\xE2\x80\x93" "20 kHz).");
            }
            else
            {
                out.highCard.statusText = "Correcto";
                out.highCard.status = StatusLevel::Good;
                out.strengths.push_back ("Brillo y aire en agudos dentro de m\xC3\xA1rgenes saludables.");
            }
        }

        // Narrative summary
        std::ostringstream oss;
        oss << "Balance tonal (" << getMusicModeName (profile.mode) << "): Graves " << fmtDb (bassRel)
            << " rel., Medios " << fmtDb (midRel) << " rel., Agudos " << fmtDb (highRel)
            << " rel. Centroide espectral estimado: " << std::fixed << std::setprecision (0)
            << b.spectralCentroidHz << " Hz (inclinaci\xC3\xB3n aprox. " << std::setprecision (2)
            << b.spectralTiltDbPerOct << " dB/oct).";
        out.frequencySummary = oss.str();
    }
}
