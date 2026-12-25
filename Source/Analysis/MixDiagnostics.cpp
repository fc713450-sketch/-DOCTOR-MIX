#include "MixDiagnostics.h"
#include "FrequencyAnalysis.h"
#include "VocalAnalysis.h"
#include "RecommendationEngine.h"
#include <juce_core/juce_core.h>
#include <algorithm>
#include <cmath>
#include <iomanip>
#include <sstream>

namespace DoctorMix
{
    namespace
    {
        std::string fmtNum (float v, int decimals = 1)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision (decimals) << v;
            return oss.str();
        }
    }

    MixDiagnosisResult MixDiagnostics::analyze (const AnalysisSnapshot& snapshot, MusicMode mode)
    {
        MixDiagnosisResult r;
        r.mode = mode;
        r.timestamp = juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H:%M:%S").toStdString();

        const ModeTargetProfile profile = FrequencyAnalysis::getProfileForMode (mode);
        r.targetLowRelDb  = profile.bandLowDb;
        r.targetHighRelDb = profile.bandHighDb;

        // If insufficient audio data, DO NOT fabricate diagnostic conclusions!
        if (! snapshot.hasValidData)
        {
            r.hasValidAnalysis = false;
            r.overallScore = 0;
            r.overallVerdict = (snapshot.state == AnalysisState::InsufficientData)
                ? "An\xC3\xA1lisis insuficiente"
                : "Esperando audio";

            auto makeEmpty = [] (const char* title, const char* detail) {
                CardDiagnosis c;
                c.title = title;
                c.statusText = "Sin Datos";
                c.detailText = detail;
                c.status = StatusLevel::Unknown;
                c.meter01 = 0.0f;
                return c;
            };

            r.vocalCard       = makeEmpty ("Voz Principal", "Estimaci\xC3\xB3n central 300 Hz\xE2\x80\x93" "4 kHz");
            r.bassCard        = makeEmpty ("Graves",        "Rango: 20 \xE2\x80\x93 120 Hz");
            r.midCard         = makeEmpty ("Medios",        "Rango: 250 Hz \xE2\x80\x93 4 kHz");
            r.highCard        = makeEmpty ("Agudos",        "Rango: 8 kHz \xE2\x80\x93 20 kHz");
            r.dynamicsCard    = makeEmpty ("Din\xC3\xA1mica", "Rango Din\xC3\xA1mico: -- dB");
            r.compressionCard = makeEmpty ("Compresi\xC3\xB3n", "Factor de cresta: -- dB");
            r.stereoCard      = makeEmpty ("Est\xC3\xA9reo",  "Imagen Est\xC3\xA9reo: -- %");

            if (snapshot.state == AnalysisState::Analyzing)
            {
                r.adviceSummary = "Analizando la se\xC3\xB1" "al est\xC3\xA9reo en tiempo real. Mant\xC3\xA9n la reproducci\xC3\xB3n activa en FL Studio hasta completar el tiempo seleccionado.";
                r.adviceAction  = "Espera a que finalice la captura para ver el diagn\xC3\xB3stico completo.";
            }
            else if (snapshot.state == AnalysisState::InsufficientData)
            {
                r.adviceSummary = "An\xC3\xA1lisis insuficiente: se capturaron menos de 2 segundos de audio activo por encima de -55 dBFS.";
                r.adviceAction  = "Reproduce el coro o secci\xC3\xB3n principal en FL Studio y pulsa ANALIZAR MEZCLA de nuevo.";
            }
            else
            {
                r.adviceSummary = "Presiona ANALIZAR MEZCLA mientras reproduces tu pista en FL Studio para obtener mediciones reales y recomendaciones personalizadas.";
                r.adviceAction  = "Selecciona el modo musical (" + std::string (getMusicModeName (mode)) + ") y la duraci\xC3\xB3n antes de iniciar.";
            }

            r.vocalSummary     = "An\xC3\xA1lisis insuficiente para estimar la presencia vocal.";
            r.frequencySummary = "An\xC3\xA1lisis insuficiente para evaluar el balance de frecuencias.";
            r.dynamicsSummary  = "An\xC3\xA1lisis insuficiente para evaluar la din\xC3\xA1mica.";
            r.stereoSummary    = "An\xC3\xA1lisis insuficiente para evaluar la imagen est\xC3\xA9reo.";
            return r;
        }

        r.hasValidAnalysis = true;

        // 1. Frequency & Vocal evaluations
        FrequencyAnalysis::evaluate (snapshot, profile, r);
        VocalAnalysis::evaluate (snapshot, profile, r);

        // 2. Dynamics card
        const LevelAndDynamicMetrics& lv = snapshot.levels;
        r.dynamicsCard.title = "Din\xC3\xA1mica";
        r.dynamicsCard.detailText = "Rango Din\xC3\xA1mico: " + fmtNum (lv.dynamicRangeDb) + " dB";
        r.dynamicsCard.meter01 = std::clamp (lv.dynamicRangeDb / 18.0f, 0.12f, 0.96f);

        if (lv.clippingDetected)
        {
            r.dynamicsCard.statusText = "Clipping";
            r.dynamicsCard.status = StatusLevel::Critical;
            r.detectedIssues.push_back ("Clipping detectado: " + std::to_string (lv.clippedSamples)
                                        + " muestras >= -0.004 dBFS (True Peak est.: " + fmtNum (lv.truePeakDb) + " dBTP).");
        }
        else if (lv.dynamicRangeDb < profile.drMinDb - 2.0f)
        {
            r.dynamicsCard.statusText = "Muy Limitada";
            r.dynamicsCard.status = StatusLevel::Critical;
            r.detectedIssues.push_back ("Rango din\xC3\xA1mico reducido (" + fmtNum (lv.dynamicRangeDb) + " dB) para " + std::string (getMusicModeName (mode)) + ".");
        }
        else if (lv.dynamicRangeDb < profile.drMinDb)
        {
            r.dynamicsCard.statusText = "Comprimida";
            r.dynamicsCard.status = StatusLevel::Warning;
            r.detectedIssues.push_back ("La din\xC3\xA1mica est\xC3\xA1 algo ajustada (" + fmtNum (lv.dynamicRangeDb) + " dB).");
        }
        else if (lv.dynamicRangeDb > profile.drMaxDb + 3.0f)
        {
            r.dynamicsCard.statusText = "Muy Abierta";
            r.dynamicsCard.status = StatusLevel::Warning;
            r.detectedIssues.push_back ("Rango din\xC3\xA1mico muy amplio (" + fmtNum (lv.dynamicRangeDb) + " dB); podr\xC3\xAD" "a requerir control suave en bus master.");
        }
        else
        {
            r.dynamicsCard.statusText = "Bien";
            r.dynamicsCard.status = StatusLevel::Good;
            r.strengths.push_back ("Rango din\xC3\xA1mico saludable (" + fmtNum (lv.dynamicRangeDb) + " dB) sin clipping.");
        }

        // 3. Compression card (crest factor + compression estimate)
        r.compressionCard.title = "Compresi\xC3\xB3n";
        r.compressionCard.meter01 = std::clamp (lv.compressionEst01, 0.12f, 0.96f);
        if (lv.crestFactorDb < profile.crestMinDb - 1.5f)
        {
            r.compressionCard.statusText = "Exceso";
            r.compressionCard.detailText = "Cresta baja: " + fmtNum (lv.crestFactorDb) + " dB";
            r.compressionCard.status = StatusLevel::Critical;
            r.detectedIssues.push_back ("Factor de cresta muy bajo (" + fmtNum (lv.crestFactorDb) + " dB): posible sobrecompresi\xC3\xB3n o limitaci\xC3\xB3n agresiva.");
        }
        else if (lv.crestFactorDb < profile.crestMinDb)
        {
            r.compressionCard.statusText = "Posible Exceso";
            r.compressionCard.detailText = "Revisa la din\xC3\xA1mica general";
            r.compressionCard.status = StatusLevel::Warning;
            r.detectedIssues.push_back ("Compresi\xC3\xB3n general intensa (factor de cresta " + fmtNum (lv.crestFactorDb) + " dB).");
        }
        else if (lv.crestFactorDb > profile.crestMaxDb + 2.5f)
        {
            r.compressionCard.statusText = "Suave / Baja";
            r.compressionCard.detailText = "Cresta alta: " + fmtNum (lv.crestFactorDb) + " dB";
            r.compressionCard.status = StatusLevel::Warning;
        }
        else
        {
            r.compressionCard.statusText = "Equilibrada";
            r.compressionCard.detailText = "Cresta: " + fmtNum (lv.crestFactorDb) + " dB";
            r.compressionCard.status = StatusLevel::Good;
            r.strengths.push_back ("Nivel de compresi\xC3\xB3n y pegada de transientes equilibrados (cresta " + fmtNum (lv.crestFactorDb) + " dB).");
        }

        // 4. Stereo card
        const StereoMetrics& st = snapshot.stereo;
        r.stereoCard.title = "Est\xC3\xA9reo";
        r.stereoCard.detailText = "Imagen Est\xC3\xA9reo: " + fmtNum (st.widthPercent, 0) + " %";
        r.stereoCard.meter01 = std::clamp (st.widthPercent / 120.0f, 0.12f, 0.96f);

        if (st.correlation < 0.0f || st.phaseRiskPct > 15.0f)
        {
            r.stereoCard.statusText = "Riesgo Fase";
            r.stereoCard.status = StatusLevel::Critical;
            r.detectedIssues.push_back ("Posibles problemas de fase: correlaci\xC3\xB3n media " + fmtNum (st.correlation, 2)
                                        + " (" + fmtNum (st.phaseRiskPct, 0) + "% ventanas negativas).");
        }
        else if (std::fabs (st.balanceDb) > 1.5f)
        {
            r.stereoCard.statusText = "Desbalance";
            r.stereoCard.status = StatusLevel::Warning;
            r.detectedIssues.push_back ("Desequilibrio L/R de " + fmtNum (st.balanceDb) + " dB ("
                                        + std::string (st.balanceDb > 0.0f ? "inclinado a R" : "inclinado a L") + ").");
        }
        else if (st.widthPercent < profile.widthMinPct - 12.0f)
        {
            r.stereoCard.statusText = "Estrecha";
            r.stereoCard.status = StatusLevel::Warning;
            r.detectedIssues.push_back ("Imagen est\xC3\xA9reo estrecha (" + fmtNum (st.widthPercent, 0) + "%): podr\xC3\xAD" "a beneficiarse de mayor apertura.");
        }
        else if (st.widthPercent > profile.widthMaxPct + 12.0f || st.monoCompatDeltaDb < -4.5f)
        {
            r.stereoCard.statusText = "Muy Abierta";
            r.stereoCard.status = StatusLevel::Warning;
            r.detectedIssues.push_back ("Imagen est\xC3\xA9reo muy abierta; verifica compatibilidad mono (ca\xC3\xAD" "da " + fmtNum (st.monoCompatDeltaDb) + " dB).");
        }
        else
        {
            r.stereoCard.statusText = "Bien";
            r.stereoCard.status = StatusLevel::Good;
            r.strengths.push_back ("Imagen est\xC3\xA9reo s\xC3\xB3lida y compatible en mono (correlaci\xC3\xB3n " + fmtNum (st.correlation, 2) + ").");
        }

        // Section narratives
        {
            std::ostringstream oss;
            oss << "Pico: " << fmtNum (lv.peakMaxDb) << " dBFS | True Peak est.: " << fmtNum (lv.truePeakDb)
                << " dBTP | RMS: " << fmtNum (lv.rmsCombinedDb) << " dBFS | LUFS est. (K): "
                << fmtNum (lv.kWeightedLufsEst) << " | Cresta: " << fmtNum (lv.crestFactorDb)
                << " dB | Rango din\xC3\xA1mico: " << fmtNum (lv.dynamicRangeDb) << " dB.";
            r.dynamicsSummary = oss.str();
        }
        {
            std::ostringstream oss;
            oss << "Correlaci\xC3\xB3n: " << fmtNum (st.correlation, 2)
                << " (m\xC3\xADn: " << fmtNum (st.minCorrelation, 2)
                << ") | Anchura: " << fmtNum (st.widthPercent, 0)
                << "% | Balance L/R: " << fmtNum (st.balanceDb)
                << " dB | Delta Mono: " << fmtNum (st.monoCompatDeltaDb) << " dB.";
            r.stereoSummary = oss.str();
        }

        // Overall weighted score (0..100)
        auto statusPoints = [] (StatusLevel s) -> int {
            switch (s)
            {
                case StatusLevel::Good:     return 100;
                case StatusLevel::Warning:  return 68;
                case StatusLevel::Critical: return 38;
                case StatusLevel::Unknown:  break;
            }
            return 70;
        };

        int weightedSum = 0;
        int totalWeight = 0;
        auto addWeight = [&] (const CardDiagnosis& c, int w) {
            if (c.status != StatusLevel::Unknown)
            {
                weightedSum += statusPoints (c.status) * w;
                totalWeight += w;
            }
        };

        addWeight (r.vocalCard, 18);
        addWeight (r.bassCard, 18);
        addWeight (r.midCard, 16);
        addWeight (r.highCard, 14);
        addWeight (r.dynamicsCard, 14);
        addWeight (r.compressionCard, 10);
        addWeight (r.stereoCard, 10);

        r.overallScore = (totalWeight > 0) ? (weightedSum / totalWeight) : 0;
        if (lv.clippingDetected)
            r.overallScore = std::max (0, r.overallScore - 10);

        if (r.overallScore >= 88)      r.overallVerdict = "Excelente balance";
        else if (r.overallScore >= 75) r.overallVerdict = "Buen balance general";
        else if (r.overallScore >= 60) r.overallVerdict = "Requiere ajustes moderados";
        else                           r.overallVerdict = "Requiere revisi\xC3\xB3n t\xC3\xA9" "cnica";

        // Build actionable recommendations & "Nuestro Consejo"
        RecommendationEngine::populate (snapshot, profile, r);

        return r;
    }
}
