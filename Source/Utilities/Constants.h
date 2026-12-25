#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace DoctorMix
{
    namespace Brand
    {
        inline constexpr const char* kPluginName      = "DOCTOR MIX";
        inline constexpr const char* kDoctorWord      = "DOCTOR";
        inline constexpr const char* kMixWord         = "MIX";
        inline constexpr const char* kManufacturer    = "JL PRODUCIENDO";
        inline constexpr const char* kSubtitle        = "ANALIZADOR DE MEZCLA INTELIGENTE";
        inline constexpr const char* kHeaderTagline   = "Tu Mezcla, Nuestro An\xC3\xA1lisis";
        inline constexpr const char* kSidebarTagline  = "M\xC3\x9A" "SICA CON ALMA";
        inline constexpr const char* kFooterSlogan    = "ANALIZA  \xC2\xB7  MEJORA  \xC2\xB7  PRODUCE MEJOR";
#ifdef DOCTOR_MIX_VERSION_STRING
        inline constexpr const char* kVersion         = DOCTOR_MIX_VERSION_STRING;
#else
        inline constexpr const char* kVersion         = "1.0.0";
#endif
    }

    namespace Layout
    {
        inline constexpr int kDefaultWidth  = 1200;
        inline constexpr int kDefaultHeight = 800;
        inline constexpr int kMinWidth      = 840;
        inline constexpr int kMinHeight     = 560;
        inline constexpr int kMaxWidth      = 2100;
        inline constexpr int kMaxHeight     = 1400;
    }

    namespace DSPConstants
    {
        inline constexpr int    kFFTOrder           = 12;                     // 4096 samples
        inline constexpr int    kFFTSize            = 1 << kFFTOrder;         // 4096
        inline constexpr int    kFFTBins            = kFFTSize / 2;           // 2048
        inline constexpr int    kSpectrumPoints     = 160;                    // Log-spaced 20 Hz - 20 kHz
        inline constexpr float  kMinFrequencyHz     = 20.0f;
        inline constexpr float  kMaxFrequencyHz     = 20000.0f;
        inline constexpr float  kMinDb              = -60.0f;
        inline constexpr float  kMaxDb              = 0.0f;
        inline constexpr float  kFloorLinear        = 1.0e-6f;                // -120 dB
        inline constexpr float  kMinActiveSignalDb  = -55.0f;                 // Threshold to count active audio
        inline constexpr float  kMinValidSeconds    = 2.0f;                   // Min active audio for valid analysis
        inline constexpr double kDefaultSampleRate  = 44100.0;
        inline constexpr int    kHistoryPoints      = 120;                    // Loudness/crest trend points
        inline constexpr int    kVectorscopePoints  = 512;                    // Lissajous points
        inline constexpr int    kNumBands           = 6;                      // Sub, Bass, LowMid, Mid, Presence, High
        inline constexpr int    kRingBufferSamples  = 65536;                  // Lock-free FIFO (~1.5 s at 44.1 kHz)
    }

    enum class MusicMode : int
    {
        SalsaUrbana = 0,
        SalsaClasica,
        Reggaeton,
        Afrobeat,
        Trap,
        Detroit,
        Pop,
        General,
        Count
    };

    inline const char* getMusicModeName (MusicMode mode)
    {
        switch (mode)
        {
            case MusicMode::SalsaUrbana:  return "Salsa Urbana";
            case MusicMode::SalsaClasica: return "Salsa Cl\xC3\xA1sica";
            case MusicMode::Reggaeton:    return "Reggaet\xC3\xB3n";
            case MusicMode::Afrobeat:     return "Afrobeat";
            case MusicMode::Trap:         return "Trap";
            case MusicMode::Detroit:      return "Detroit";
            case MusicMode::Pop:          return "Pop";
            case MusicMode::General:      return "General";
            case MusicMode::Count:        break;
        }
        return "General";
    }

    enum class AnalysisDuration : int
    {
        Sec10 = 0,
        Sec15,
        Sec30,
        Sec60,
        Sec90,
        Sec120,
        Continuous,
        Count
    };

    inline const char* getDurationName (AnalysisDuration d)
    {
        switch (d)
        {
            case AnalysisDuration::Sec10:      return "10 seg.";
            case AnalysisDuration::Sec15:      return "15 seg.";
            case AnalysisDuration::Sec30:      return "30 seg.";
            case AnalysisDuration::Sec60:      return "60 seg.";
            case AnalysisDuration::Sec90:      return "90 seg.";
            case AnalysisDuration::Sec120:     return "120 seg.";
            case AnalysisDuration::Continuous: return "Continuo";
            case AnalysisDuration::Count:      break;
        }
        return "30 seg.";
    }

    inline float getDurationSeconds (AnalysisDuration d)
    {
        switch (d)
        {
            case AnalysisDuration::Sec10:      return 10.0f;
            case AnalysisDuration::Sec15:      return 15.0f;
            case AnalysisDuration::Sec30:      return 30.0f;
            case AnalysisDuration::Sec60:      return 60.0f;
            case AnalysisDuration::Sec90:      return 90.0f;
            case AnalysisDuration::Sec120:     return 120.0f;
            case AnalysisDuration::Continuous: return 0.0f; // 0 = no auto-stop
            case AnalysisDuration::Count:      break;
        }
        return 30.0f;
    }

    enum class AnalysisState : int
    {
        Idle = 0,
        Analyzing,
        Completed,
        InsufficientData
    };

    enum class NavigationTab : int
    {
        Overview = 0,
        Vocal,
        Frequencies,
        Dynamics,
        Stereo,
        Report,
        Count
    };

    enum class StatusLevel : int
    {
        Unknown = 0,
        Good,
        Warning,
        Critical
    };

    struct BandMetrics
    {
        // Relative band energy in dB (relative to total broadband energy, or dBFS)
        std::array<float, DSPConstants::kNumBands> bandDb {};       // Mean dBFS per band
        std::array<float, DSPConstants::kNumBands> bandRatioDb {};  // Band level minus total RMS dB
        std::array<float, DSPConstants::kNumBands> bandSharePct {}; // % of linear energy (sums ~100%)
        float bassEnergyDb       = -120.0f; // 20 - 120 Hz
        float midEnergyDb        = -120.0f; // 250 Hz - 4 kHz
        float highEnergyDb       = -120.0f; // 8 kHz - 20 kHz
        float lowMidEnergyDb     = -120.0f; // 120 - 250 Hz
        float presenceEnergyDb   = -120.0f; // 2 - 5 kHz
        float sibilanceEnergyDb  = -120.0f; // 5 - 9 kHz
        float subEnergyDb        = -120.0f; // 20 - 60 Hz
        float spectralCentroidHz = 0.0f;
        float spectralTiltDbPerOct = 0.0f;
        float spectralFlatness   = 0.0f;
    };

    struct VocalEstimateMetrics
    {
        float centerMidRatioDb   = 0.0f;    // Mid vs Side energy ratio in 300 Hz - 4 kHz
        float vocalBandRelDb     = -120.0f; // Center 300 Hz - 4 kHz vs total mix RMS
        float presenceRelDb      = -120.0f; // Center 2 - 5 kHz vs vocal band
        float sibilanceRelDb     = -120.0f; // Center 5 - 9 kHz vs vocal band
        float mudMaskingRelDb    = -120.0f; // 200 - 500 Hz vs vocal band
        float vocalScore01       = 0.0f;    // Estimated prominence 0..1
        bool  hasSufficientCenter = false;
    };

    struct LevelAndDynamicMetrics
    {
        float peakLeftDb         = -120.0f;
        float peakRightDb        = -120.0f;
        float peakMaxDb          = -120.0f;
        float truePeakDb         = -120.0f; // 4x oversampled estimate
        float rmsLeftDb          = -120.0f;
        float rmsRightDb         = -120.0f;
        float rmsCombinedDb      = -120.0f;
        float momentaryMaxRmsDb  = -120.0f;
        float quietestActiveRmsDb = -120.0f;
        float crestFactorDb      = 0.0f;    // Peak - RMS
        float dynamicRangeDb     = 0.0f;    // P95 short-term RMS - P10 active short-term RMS
        float kWeightedLufsEst   = -120.0f; // Integrated K-weighted RMS estimate (LUFS-like)
        float compressionEst01   = 0.0f;    // 0 = very dynamic, 1 = heavily compressed
        uint64_t clippedSamples  = 0;
        bool  clippingDetected   = false;
    };

    struct StereoMetrics
    {
        float correlation        = 1.0f;    // -1 .. +1
        float minCorrelation     = 1.0f;    // Worst sustained correlation window
        float widthPercent       = 0.0f;    // 0% (mono) .. 100%+ (wide)
        float midEnergyDb        = -120.0f;
        float sideEnergyDb       = -120.0f;
        float midSideRatioDb     = 0.0f;
        float balanceDb          = 0.0f;    // +dB Right, -dB Left
        float monoCompatDeltaDb  = 0.0f;    // Mono summed RMS - Stereo RMS (dB)
        float phaseRiskPct       = 0.0f;    // % of frames with correlation < 0
    };

    struct AnalysisSnapshot
    {
        AnalysisState state      = AnalysisState::Idle;
        bool   hasValidData      = false;
        double sampleRate        = DSPConstants::kDefaultSampleRate;
        float  elapsedSeconds    = 0.0f;
        float  activeSeconds     = 0.0f;
        float  targetSeconds     = 30.0f;
        float  progress01        = 0.0f;
        uint64_t totalFramesAnalyzed = 0;

        // Live meter values (always updated even when Idle so plugin responds immediately)
        float livePeakLeftDb     = -120.0f;
        float livePeakRightDb    = -120.0f;
        float liveRmsLeftDb      = -120.0f;
        float liveRmsRightDb     = -120.0f;
        float liveCorrelation    = 1.0f;

        // Spectrum curves (log-spaced 20 Hz - 20 kHz, in dBFS)
        std::array<float, DSPConstants::kSpectrumPoints> liveSpectrumDb {};
        std::array<float, DSPConstants::kSpectrumPoints> avgSpectrumDb {};
        std::array<float, DSPConstants::kSpectrumPoints> peakHoldSpectrumDb {};
        std::array<float, DSPConstants::kSpectrumPoints> midSpectrumDb {};
        std::array<float, DSPConstants::kSpectrumPoints> sideSpectrumDb {};

        // Time-series history (for Dynamics tab)
        std::array<float, DSPConstants::kHistoryPoints> rmsHistoryDb {};
        std::array<float, DSPConstants::kHistoryPoints> crestHistoryDb {};
        int historyWriteCount = 0;

        // Vectorscope points (normalized -1..1)
        std::array<float, DSPConstants::kVectorscopePoints> scopeL {};
        std::array<float, DSPConstants::kVectorscopePoints> scopeR {};
        int scopeCount = 0;

        LevelAndDynamicMetrics levels;
        StereoMetrics          stereo;
        BandMetrics            bands;
        VocalEstimateMetrics   vocal;
    };

    struct CardDiagnosis
    {
        std::string title;
        std::string statusText;
        std::string detailText;
        StatusLevel status = StatusLevel::Unknown;
        float       meter01 = 0.0f; // Bar fill 0..1
    };

    struct RecommendationItem
    {
        std::string category;
        std::string severity; // "Alta", "Media", "Baja", "Positiva"
        std::string issue;
        std::string action;
        StatusLevel level = StatusLevel::Good;
    };

    struct MixDiagnosisResult
    {
        bool        hasValidAnalysis = false;
        MusicMode   mode             = MusicMode::SalsaUrbana;
        int         overallScore     = 0;       // 0..100
        std::string overallVerdict   = "Sin an\xC3\xA1lisis";
        std::string timestamp;

        // 7 Overview Cards (matching reference image order)
        CardDiagnosis vocalCard;
        CardDiagnosis bassCard;
        CardDiagnosis midCard;
        CardDiagnosis highCard;
        CardDiagnosis dynamicsCard;
        CardDiagnosis compressionCard;
        CardDiagnosis stereoCard;

        // "Nuestro Consejo" right card
        std::string adviceSummary;
        std::string adviceAction;

        // Extended section diagnostics
        std::vector<std::string> strengths;
        std::vector<std::string> detectedIssues;
        std::vector<RecommendationItem> recommendations;

        // Section narratives for Report & Detail tabs
        std::string vocalSummary;
        std::string frequencySummary;
        std::string dynamicsSummary;
        std::string stereoSummary;

        // Target reference windows for active MusicMode (for frequency chart overlays)
        std::array<float, DSPConstants::kNumBands> targetLowRelDb {};
        std::array<float, DSPConstants::kNumBands> targetHighRelDb {};
    };
}
