#include "VocalAnalysis.h"
#include <algorithm>
#include <iomanip>
#include <sstream>

namespace DoctorMix
{
    void VocalAnalysis::evaluate (const AnalysisSnapshot& snapshot,
                                  const ModeTargetProfile& profile,
                                  MixDiagnosisResult& out)
    {
        const VocalEstimateMetrics& v = snapshot.vocal;
        out.vocalCard.title = "Voz Principal";

        if (! v.hasSufficientCenter)
        {
            out.vocalCard.statusText = "Sin Estimaci\xC3\xB3n";
            out.vocalCard.detailText = "Se\xC3\xB1" "al central insuficiente";
            out.vocalCard.status = StatusLevel::Unknown;
            out.vocalCard.meter01 = 0.0f;
            out.vocalSummary = "No se detect\xC3\xB3 suficiente energ\xC3\xAD" "a central en el rango vocal (300 Hz\xE2\x80\x93" "4 kHz). Nota: esta es una estimaci\xC3\xB3n a partir de una mezcla est\xC3\xA9reo y no una separaci\xC3\xB3n vocal exacta.";
            return;
        }

        out.vocalCard.meter01 = std::clamp (v.vocalScore01, 0.12f, 0.96f);

        if (v.vocalBandRelDb < profile.vocalBandMinDb - 2.0f || v.centerMidRatioDb < profile.vocalMidRatioMin - 2.0f)
        {
            out.vocalCard.statusText = "Muy Baja";
            out.vocalCard.detailText = "Recomendaci\xC3\xB3n: Sube nivel central";
            out.vocalCard.status = StatusLevel::Warning;
            out.detectedIssues.push_back ("Estimaci\xC3\xB3n vocal: el rango central (300 Hz\xE2\x80\x93" "4 kHz) parece retra\xC3\xAD" "do respecto al resto de la mezcla.");
        }
        else if (v.vocalBandRelDb < profile.vocalBandMinDb)
        {
            out.vocalCard.statusText = "Liger. Baja";
            out.vocalCard.detailText = "Revisa presencia 2\xE2\x80\x93" "5 kHz";
            out.vocalCard.status = StatusLevel::Warning;
            out.detectedIssues.push_back ("Estimaci\xC3\xB3n vocal: posible falta de presencia de la voz principal frente a los instrumentos.");
        }
        else if (v.vocalBandRelDb > profile.vocalBandMaxDb + 1.5f)
        {
            out.vocalCard.statusText = "Muy Alta";
            out.vocalCard.detailText = "Posible exceso en 300 Hz\xE2\x80\x93" "4 kHz";
            out.vocalCard.status = StatusLevel::Warning;
            out.detectedIssues.push_back ("Estimaci\xC3\xB3n vocal: la banda central 300 Hz\xE2\x80\x93" "4 kHz destaca excesivamente sobre el instrumental.");
        }
        else
        {
            out.vocalCard.statusText = "Correcto";
            out.vocalCard.detailText = "Presencia central estimada ok";
            out.vocalCard.status = StatusLevel::Good;
            out.strengths.push_back ("Balance central en zona vocal (estimaci\xC3\xB3n) dentro del rango esperado.");
        }

        // Check sibilance and mud masking inside the vocal region
        const bool highSibilance = (v.sibilanceRelDb > -7.5f);
        const bool mudMasking    = (v.mudMaskingRelDb > 2.0f);
        if (highSibilance)
            out.detectedIssues.push_back ("Energ\xC3\xAD" "a alta en zona de sibilancia (5\xE2\x80\x93" "9 kHz central): eval\xC3\xBA" "a un de-esser.");
        if (mudMasking)
            out.detectedIssues.push_back ("Posible enmascaramiento de voz por acumulaci\xC3\xB3n en 200\xE2\x80\x93" "500 Hz.");

        std::ostringstream oss;
        oss << std::fixed << std::setprecision (1)
            << "ESTIMACI\xC3\x93N VOCAL (basada en canal Mid 300 Hz\xE2\x80\x93" "4 kHz; no realiza separaci\xC3\xB3n vocal): "
            << "Relaci\xC3\xB3n Mid/Side = " << v.centerMidRatioDb << " dB, "
            << "Presencia (2\xE2\x80\x93" "5 kHz) = " << v.presenceRelDb << " dB rel., "
            << "Sibilancia (5\xE2\x80\x93" "9 kHz) = " << v.sibilanceRelDb << " dB rel., "
            << "Riesgo de enmascaramiento (200\xE2\x80\x93" "500 Hz) = " << v.mudMaskingRelDb << " dB rel.";
        out.vocalSummary = oss.str();
    }
}
