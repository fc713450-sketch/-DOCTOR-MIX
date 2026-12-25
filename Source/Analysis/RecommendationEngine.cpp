#include "RecommendationEngine.h"
#include <cmath>
#include <sstream>

namespace DoctorMix
{
    void RecommendationEngine::populate (const AnalysisSnapshot& snapshot,
                                         const ModeTargetProfile& profile,
                                         MixDiagnosisResult& r)
    {
        // Clipping takes highest priority
        if (snapshot.levels.clippingDetected)
        {
            r.recommendations.push_back ({
                "Nivel / True Peak", "Alta",
                "Se detect\xC3\xB3 clipping o True Peak sobre 0 dBTP.",
                "Reduce la ganancia del bus master o ajusta el techo del limitador a -1.0 dBTP para evitar distorsi\xC3\xB3n en conversi\xC3\xB3n a MP3/streaming.",
                StatusLevel::Critical
            });
        }

        // Vocal guidance
        if (r.vocalCard.status == StatusLevel::Warning || r.vocalCard.status == StatusLevel::Critical)
        {
            const bool isLow = (r.vocalCard.statusText == "Muy Baja" || r.vocalCard.statusText == "Liger. Baja");
            r.recommendations.push_back ({
                "Voz Principal (Est.)", "Media",
                isLow ? "La banda vocal central parece quedar atr\xC3\xA1s." : "La banda vocal central destaca por encima del promedio.",
                isLow ? "Prueba subir la voz +1 a +2 dB, despejar 2\xE2\x80\x93" "4 kHz en guitarras/teclados o revisar compresi\xC3\xB3n vocal."
                      : "Revisa si la voz sobresale +1 a +2 dB o suaviza la regi\xC3\xB3n de 2\xE2\x80\x93" "4 kHz con EQ din\xC3\xA1mica.",
                r.vocalCard.status
            });
        }

        // Bass guidance
        if (r.bassCard.status != StatusLevel::Good && r.bassCard.status != StatusLevel::Unknown)
        {
            const bool high = (r.bassCard.statusText == "Exceso" || r.bassCard.statusText == "Algo Alto");
            r.recommendations.push_back ({
                "Graves (20\xE2\x80\x93" "120 Hz)", high ? "Alta" : "Media",
                high ? "Acumulaci\xC3\xB3n excesiva en la zona grave." : "Falta de energ\xC3\xAD" "a en sub/bajo.",
                high ? "Aplica un filtro pasa-altos suave a elementos no graves (80\xE2\x80\x93" "120 Hz) y controla el balance kick/bajo con sidechain o EQ."
                     : "Refuerza ligeramente entre 50\xE2\x80\x93" "90 Hz en bajo/kick o controla subgraves inaudibles que roban headroom.",
                r.bassCard.status
            });
        }

        // Mid guidance
        if (r.midCard.status != StatusLevel::Good && r.midCard.status != StatusLevel::Unknown)
        {
            const bool high = (r.midCard.statusText == "Acumulaci\xC3\xB3n" || r.midCard.statusText == "Algo Alto");
            r.recommendations.push_back ({
                "Medios (250 Hz\xE2\x80\x93" "4 kHz)", "Media",
                high ? "Exceso de densidad en frecuencias medias." : "Zona media poco definida.",
                high ? "Identifica resonancias entre 300 Hz y 2.5 kHz y aplica cortes anchos suaves (-1.5 a -3 dB) para abrir espacio."
                     : "Revisa el cuerpo de instrumentos arm\xC3\xB3nicos y voces en 400 Hz\xE2\x80\x93" "2 kHz para recuperar claridad.",
                r.midCard.status
            });
        }

        // High guidance
        if (r.highCard.status != StatusLevel::Good && r.highCard.status != StatusLevel::Unknown)
        {
            const bool high = (r.highCard.statusText == "Exceso Brillo" || r.highCard.statusText == "Posible Exceso");
            r.recommendations.push_back ({
                "Agudos (8\xE2\x80\x93" "20 kHz)", "Media",
                high ? "Posible exceso de brillo o aspereza." : "Mezcla algo opaca en frecuencias altas.",
                high ? "Suaviza hi-hats/brillos con shelf de -1 a -2.5 dB sobre 8 kHz o un de-esser en bus de percusi\xC3\xB3n/voz."
                     : "Considera un realce suave de aire (+1 a +2 dB sobre 10\xE2\x80\x93" "12 kHz) sin exagerar sibilancias.",
                r.highCard.status
            });
        }

        // Dynamics & Compression
        if (r.compressionCard.status == StatusLevel::Warning || r.compressionCard.status == StatusLevel::Critical
            || r.dynamicsCard.status == StatusLevel::Warning || r.dynamicsCard.status == StatusLevel::Critical)
        {
            if (! snapshot.levels.clippingDetected)
            {
                const bool overCompressed = (snapshot.levels.crestFactorDb < profile.crestMinDb);
                r.recommendations.push_back ({
                    "Din\xC3\xA1mica / Compresi\xC3\xB3n",
                    (r.compressionCard.status == StatusLevel::Critical || r.dynamicsCard.status == StatusLevel::Critical) ? "Alta" : "Media",
                    overCompressed ? "Compresi\xC3\xB3n o limitaci\xC3\xB3n intensa detectada." : "Amplia variaci\xC3\xB3n din\xC3\xA1mica detectada.",
                    overCompressed ? "Relaja el threshold del compresor/limitador en 1.5\xE2\x80\x93" "3 dB y usa ataques m\xC3\xA1s lentos para recuperar pegada."
                                   : "Aplica compresi\xC3\xB3n de bus muy suave (2:1, 1\xE2\x80\x93" "2 dB GR) para cohesionar la mezcla.",
                    overCompressed ? r.compressionCard.status : r.dynamicsCard.status
                });
            }
        }

        // Stereo
        if (r.stereoCard.status != StatusLevel::Good && r.stereoCard.status != StatusLevel::Unknown)
        {
            std::string act;
            if (snapshot.stereo.correlation < 0.0f)
                act = "Revisa efectos de ensanchamiento est\xC3\xA9reo, retrasos L/R o polaridad invertida; mant\xC3\xA9n los graves (<120 Hz) en mono.";
            else if (std::fabs (snapshot.stereo.balanceDb) > 1.5f)
                act = "Corrige el paneo o nivel de elementos laterales para centrar el balance L/R cerca de 0 dB.";
            else
                act = "Ajusta la apertura de teclados, coros y reverbs laterales comprobando siempre la suma a mono.";

            r.recommendations.push_back ({
                "Imagen Est\xC3\xA9reo",
                (r.stereoCard.status == StatusLevel::Critical) ? "Alta" : "Media",
                r.stereoCard.statusText,
                act,
                r.stereoCard.status
            });
        }

        if (r.recommendations.empty())
        {
            r.recommendations.push_back ({
                "Balance General", "Positiva",
                "Todos los par\xC3\xA1metros principales est\xC3\xA1n dentro de rango.",
                "Compara tu mezcla contra una referencia comercial de " + std::string (getMusicModeName (profile.mode))
                + " y escucha en mono y altavoces peque\xC3\xB1os antes de exportar.",
                StatusLevel::Good
            });
        }

        // Compose concise "Nuestro Consejo" panel text
        std::vector<std::string> shortFindings;
        if (snapshot.levels.clippingDetected)
            shortFindings.push_back ("Se detect\xC3\xB3 clipping digital en los picos.");
        if (r.vocalCard.statusText == "Muy Baja" || r.vocalCard.statusText == "Liger. Baja")
            shortFindings.push_back ("La voz estimada se encuentra un poco baja en la mezcla.");
        if (r.bassCard.status != StatusLevel::Good && r.bassCard.status != StatusLevel::Unknown)
            shortFindings.push_back ("Los graves muestran " + r.bassCard.statusText + " para " + std::string (getMusicModeName (profile.mode)) + ".");
        if (r.midCard.status != StatusLevel::Good && r.midCard.status != StatusLevel::Unknown)
            shortFindings.push_back ("Revisa la densidad de medios (250 Hz\xE2\x80\x93" "4 kHz).");
        if (r.highCard.statusText == "Posible Exceso" || r.highCard.statusText == "Exceso Brillo")
            shortFindings.push_back ("Tambi\xC3\xA9n se detecta un posible exceso de brillo en los agudos.");
        if (r.highCard.statusText == "Oscura")
            shortFindings.push_back ("Los agudos lucen algo apagados y podr\xC3\xAD" "an necesitar m\xC3\xA1s aire.");
        if (r.stereoCard.status == StatusLevel::Critical)
            shortFindings.push_back ("Alerta de fase o correlaci\xC3\xB3n negativa en el est\xC3\xA9reo.");

        if (shortFindings.empty())
        {
            r.adviceSummary = "Tu mezcla presenta un balance general muy s\xC3\xB3lido para "
                            + std::string (getMusicModeName (profile.mode))
                            + ". Los niveles tonales, din\xC3\xA1mica e imagen est\xC3\xA9reo est\xC3\xA1n bien encaminados.";
            r.adviceAction = "Realiza una escucha de verificaci\xC3\xB3n en mono y con pista de referencia.";
        }
        else
        {
            std::ostringstream sum;
            const size_t maxItems = std::min<size_t> (2, shortFindings.size());
            for (size_t i = 0; i < maxItems; ++i)
            {
                if (i > 0) sum << " ";
                sum << shortFindings[i];
            }
            r.adviceSummary = sum.str();

            // Action taken from highest-priority recommendation
            r.adviceAction = r.recommendations.front().action;
            if (r.adviceAction.size() > 110)
            {
                const size_t cut = r.adviceAction.rfind (' ', 108);
                if (cut != std::string::npos)
                    r.adviceAction = r.adviceAction.substr (0, cut) + "...";
            }
        }
    }
}
