#pragma once

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace CrayLdr
{
    enum class ViewMode
    {
        Minimal = 0,
        Standard,
        Precision
    };

    enum class SpectrumMode
    {
        LR = 0,
        MS
    };

    enum class AlertSeverity
    {
        NoData = 0,
        Ok,
        Warning,
        Error
    };

    struct AlertItem
    {
        std::string code;
        std::string label;
        std::string detail;
        AlertSeverity severity = AlertSeverity::NoData;
    };

    struct HistoryEntry
    {
        std::string timestamp;
        float lufsIntegrated = -70.0f;
        float lufsShortTerm  = -70.0f;
        float samplePeakDb   = -70.0f;
        float truePeakDb     = -70.0f;
        float correlation    = 0.0f;
        int   clipEvents     = 0;
        AlertSeverity status = AlertSeverity::NoData;
        std::string note;
        bool hasIntegratedLufs = false;
        bool hasShortTermLufs = false;
        bool hasTruePeak = false;
    };

    struct LoudnessMetrics
    {
        float integratedLufs  = -70.0f;
        float shortTermLufs   = -70.0f;
        float momentaryLufs   = -70.0f;
        float loudnessRangeLu = 0.0f;    // LRA (LU)
        float crestFactorDb   = 0.0f;    // Peak - RMS (dB), distinct from LRA
        float rmsDb           = -70.0f;
        float psrDb           = 0.0f;    // Peak to Short-Term Loudness Ratio
        float peakToAvgDiffDb = 0.0f;
        bool  hasValidData    = false;
        bool  hasLufsData     = false; // Any live LUFS value is available
        bool  hasIntegratedLufsData = false;
        bool  hasShortTermLufsData  = false;
        bool  hasMomentaryLufsData  = false;
        bool  hasRmsData      = false;
        bool  hasLraData      = false;
        bool  hasCrestFactorData = false;
        bool  hasPsrData      = false;
    };

    struct PeakMetrics
    {
        float samplePeakL     = -70.0f;  // dBFS
        float samplePeakR     = -70.0f;  // dBFS
        float samplePeakMax   = -70.0f;  // dBFS
        float truePeakL       = -70.0f;  // dBTP
        float truePeakR       = -70.0f;  // dBTP
        float truePeakMax     = -70.0f;  // dBTP
        float peakHoldL       = -70.0f;  // dBFS
        float peakHoldR       = -70.0f;  // dBFS
        float truePeakHoldMax = -70.0f;  // dBTP
        int   clipCount       = 0;
        bool  isClipping      = false;
        bool  hasValidData    = false;
        bool  hasTruePeakData = false;
    };

    struct StereoPoint
    {
        float x = 0.0f; // Side / horizontal (-1..+1)
        float y = 0.0f; // Mid / vertical (0..+1 for semicircle)
    };

    struct StereoMetrics
    {
        float correlation          = 0.0f;  // -1..+1
        float widthPercent         = 0.0f;  // 0..200% (documented: normalized Side/(Mid+Side)*200)
        float balanceDb            = 0.0f;  // negative = L, positive = R
        float monoLossDb           = 0.0f;  // difference between stereo RMS and mono sum RMS
        bool  monoCompatible       = true;
        std::array<float, 4> bandStereo = { 0.0f, 0.0f, 0.0f, 0.0f }; // 0..1 stereo activity per band
        std::vector<StereoPoint> vectorPoints;
        bool  hasValidData         = false;
        bool  hasBandData          = false;
    };

    struct TonalBandMetric
    {
        std::string name;       // GRAVES, MEDIOS, M. ALTOS, BRILLO
        std::string freqRange;  // e.g. "20–120 Hz"
        float deviationDb   = 0.0f;   // signed deviation relative to reference
        float toleranceDb   = 3.0f;
        AlertSeverity status = AlertSeverity::NoData;
        float levelDbfs = -100.0f; // Measured band-limited RMS level in dBFS
    };

    struct TonalBalanceMetrics
    {
        // Order: 0=Graves, 1=Medios, 2=M. Altos, 3=Brillo
        std::array<TonalBandMetric, 4> bands;
        std::string diagnosticBanner; // e.g. "REVISAR GRAVES" or "BALANCE EN RANGO"
        bool hasValidData = false;
        bool hasLevelData = false;
    };

    struct SpectrumMetrics
    {
        static constexpr int kNumBins = 128;
        std::array<float, kNumBins> liveDbLR {};
        std::array<float, kNumBins> liveDbMid {};
        std::array<float, kNumBins> liveDbSide {};
        std::array<float, kNumBins> referenceDb {};
        std::array<float, kNumBins> peakTraceDb {};
        bool hasValidData = false;
    };

    struct AnalysisSnapshot
    {
        bool isSimulated = true; // Explicitly marks Phase 1 demo data vs future real DSP
        double sampleRate = 48000.0;
        LoudnessMetrics     loudness;
        PeakMetrics         peaks;
        StereoMetrics       stereo;
        TonalBalanceMetrics tonal;
        SpectrumMetrics     spectrum;
        std::vector<AlertItem> alerts;
    };
} // namespace CrayLdr
