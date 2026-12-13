#include "DemoDataGenerator.h"

#include <algorithm>
#include <cmath>

namespace CrayLdr
{
    namespace
    {
        constexpr float kPi = 3.14159265358979323846f;

        float wave(double t, double freq, double phase = 0.0)
        {
            return static_cast<float>(std::sin(t * freq * 2.0 * kPi + phase));
        }

        float clampf(float v, float lo, float hi)
        {
            return std::clamp(v, lo, hi);
        }
    } // namespace

    DemoDataGenerator::DemoDataGenerator()
    {
        reset();
    }

    void DemoDataGenerator::reset()
    {
        phaseSeconds = 0.0;
        historyTimer = 0.0;
        hasFrozenSpectrum = false;
        currentSnapshot = AnalysisSnapshot {};
        currentSnapshot.isSimulated = true;
        currentSnapshot.sampleRate = 48000.0;

        currentSnapshot.tonal.bands = {{
            { "GRAVES",   "20–120 Hz",    -1.2f, 3.5f, AlertSeverity::Ok },
            { "MEDIOS",   "120 Hz–2 kHz",  0.8f, 3.0f, AlertSeverity::Ok },
            { "M. ALTOS", "2–7.5 kHz",    -0.9f, 3.0f, AlertSeverity::Ok },
            { "BRILLO",   "7.5–20 kHz",   -1.8f, 3.5f, AlertSeverity::Ok }
        }};
    }

    void DemoDataGenerator::advance(double deltaSeconds, const SessionState& state)
    {
        if (state.isHoldEnabled() && currentSnapshot.loudness.hasValidData)
        {
            rebuildAlerts(state);
            return;
        }

        phaseSeconds += deltaSeconds;
        historyTimer += deltaSeconds;

        const double t = phaseSeconds;
        const auto& target = state.getActiveTarget();

        currentSnapshot.isSimulated = true;
        currentSnapshot.sampleRate = 48000.0;

        // Loudness & Dynamics (demo values hovering around target with slight offset for visual feedback)
        auto& l = currentSnapshot.loudness;
        l.hasValidData    = true;
        l.integratedLufs  = target.targetLufs - 0.6f + 0.18f * wave(t, 0.06);
        l.shortTermLufs   = target.targetLufs - 1.3f + 1.45f * wave(t, 0.19, 0.4) + 0.45f * wave(t, 0.51);
        l.momentaryLufs   = l.shortTermLufs + 0.8f * wave(t, 0.77, 1.1);
        l.loudnessRangeLu = 5.8f + 0.9f * wave(t, 0.08, 0.7);
        l.rmsDb           = l.shortTermLufs - 1.8f;
        l.crestFactorDb   = 9.6f + 1.4f * wave(t, 0.31, 0.2); // distinct from LRA
        l.psrDb           = clampf(12.2f + 1.8f * wave(t, 0.23, 2.0), 4.0f, 22.0f);
        l.peakToAvgDiffDb = l.crestFactorDb;

        // Peaks (Sample Peak dBFS vs True Peak dBTP)
        auto& p = currentSnapshot.peaks;
        p.hasValidData  = true;
        const float beat = 0.5f + 0.5f * std::pow(std::abs(wave(t, 1.05)), 2.5f);
        p.samplePeakL   = clampf(-6.2f + 4.9f * beat + 0.3f * wave(t, 0.83), -60.0f, 0.0f);
        p.samplePeakR   = clampf(-6.4f + 4.8f * beat - 0.25f * wave(t, 0.67), -60.0f, 0.0f);
        p.samplePeakMax = std::max(p.samplePeakL, p.samplePeakR);
        // True peak slightly higher due to inter-sample reconstruction
        p.truePeakL     = clampf(p.samplePeakL + 0.35f + 0.1f * wave(t, 0.41), -60.0f, 1.5f);
        p.truePeakR     = clampf(p.samplePeakR + 0.38f + 0.1f * wave(t, 0.37), -60.0f, 1.5f);
        p.truePeakMax   = std::max(p.truePeakL, p.truePeakR);

        p.peakHoldL       = std::max(p.peakHoldL, p.samplePeakL);
        p.peakHoldR       = std::max(p.peakHoldR, p.samplePeakR);
        p.truePeakHoldMax = std::max(p.truePeakHoldMax, p.truePeakMax);
        p.isClipping      = p.truePeakMax > 0.0f || p.samplePeakMax >= -0.05f;
        if (p.isClipping && p.clipCount < 99)
            p.clipCount += 1;

        // Stereo Field (respects Mono Check visually)
        auto& s = currentSnapshot.stereo;
        s.hasValidData = true;
        if (state.isMonoCheckEnabled())
        {
            s.correlation    = 1.0f;
            s.widthPercent   = 0.0f;
            s.balanceDb      = 0.0f;
            s.monoLossDb     = 0.0f;
            s.monoCompatible = true;
            s.bandStereo     = { 0.08f, 0.08f, 0.08f, 0.08f };
        }
        else
        {
            s.correlation    = clampf(0.82f + 0.14f * wave(t, 0.17, 0.3), -1.0f, 1.0f);
            s.widthPercent   = clampf(62.0f + 16.0f * wave(t, 0.13, 1.0), 0.0f, 200.0f);
            s.balanceDb      = 0.25f * wave(t, 0.21, 0.8);
            s.monoLossDb     = 0.9f + 0.4f * std::abs(wave(t, 0.15));
            s.monoCompatible = s.correlation >= target.minCorrelation;
            s.bandStereo     = {
                clampf(0.18f + 0.08f * wave(t, 0.43), 0.0f, 1.0f),
                clampf(0.55f + 0.16f * wave(t, 0.37, 0.9), 0.0f, 1.0f),
                clampf(0.72f + 0.18f * wave(t, 0.29, 1.7), 0.0f, 1.0f),
                clampf(0.81f + 0.15f * wave(t, 0.23, 2.4), 0.0f, 1.0f)
            };
        }

        // Vectorscope points (semicircular Lissajous demo cloud)
        constexpr int kPoints = 96;
        s.vectorPoints.resize(kPoints);
        const float spread = state.isMonoCheckEnabled() ? 0.02f : 0.42f;
        for (int i = 0; i < kPoints; ++i)
        {
            const float u = static_cast<float>(i) / static_cast<float>(kPoints - 1);
            const float env = 0.22f + 0.65f * std::abs(std::sin(u * 4.0f * kPi + static_cast<float>(t * 2.1)));
            const float side = spread * env * std::sin(u * 9.0f * kPi + static_cast<float>(t * 3.4));
            const float mid  = clampf(env * (0.55f + 0.38f * std::cos(u * 5.0f * kPi - static_cast<float>(t * 1.9))), 0.04f, 0.96f);
            s.vectorPoints[static_cast<size_t>(i)] = { clampf(side, -0.92f, 0.92f), mid };
        }

        // Tonal Balance
        auto& tb = currentSnapshot.tonal;
        tb.hasValidData = true;
        const std::array<float, 4> devs = {
            -4.1f + 0.9f * wave(t, 0.11, 0.2),   // slightly below target -> demonstrates amber/red warning clearly
             1.6f + 0.7f * wave(t, 0.14, 1.1),
            -1.4f + 0.6f * wave(t, 0.17, 2.0),
            -2.9f + 0.8f * wave(t, 0.13, 0.7)
        };
        const std::array<const char*, 4> names  = { "GRAVES", "MEDIOS", "M. ALTOS", "BRILLO" };
        const std::array<const char*, 4> ranges = { "20–120 Hz", "120 Hz–2 kHz", "2–7.5 kHz", "7.5–20 kHz" };

        std::string worstBand;
        float worstRatio = 0.0f;
        for (size_t i = 0; i < 4; ++i)
        {
            const float tol = target.tonalToleranceDb[i];
            auto& b = tb.bands[i];
            b.name        = names[i];
            b.freqRange   = ranges[i];
            b.deviationDb = devs[i];
            b.toleranceDb = tol;

            const float ratio = std::abs(devs[i]) / std::max(tol, 0.5f);
            if (ratio <= 0.82f)
                b.status = AlertSeverity::Ok;
            else if (ratio <= 1.05f)
                b.status = AlertSeverity::Warning;
            else
                b.status = AlertSeverity::Error;

            if (ratio > 1.05f && ratio > worstRatio)
            {
                worstRatio = ratio;
                worstBand = b.name;
            }
        }
        tb.diagnosticBanner = worstBand.empty()
            ? (state.isUseSpanish() ? "BALANCE EN RANGO" : "BALANCE IN RANGE")
            : ((state.isUseSpanish() ? "REVISAR " : "CHECK ") + worstBand);

        // Spectrum (128 log bins, 20 Hz .. 20 kHz)
        if (!state.isSpectrumFrozen())
        {
            auto& sp = currentSnapshot.spectrum;
            sp.hasValidData = true;
            for (int i = 0; i < SpectrumMetrics::kNumBins; ++i)
            {
                const float x = static_cast<float>(i) / static_cast<float>(SpectrumMetrics::kNumBins - 1);
                // Smooth pink-tilt master reference curve
                const float ref = -17.0f - 18.0f * std::pow(x, 0.85f) + 2.2f * std::exp(-std::pow((x - 0.14f) / 0.09f, 2.0f));
                const float ripple =
                    3.0f * std::sin(x * 26.0f + static_cast<float>(t * 1.9)) * (0.4f + 0.6f * std::abs(wave(t, 0.55))) +
                    1.8f * std::cos(x * 48.0f - static_cast<float>(t * 2.7)) +
                    1.6f * std::exp(-std::pow((x - 0.52f) / 0.08f, 2.0f));
                const float lr = clampf(ref + ripple - 1.2f + 2.0f * std::exp(-std::pow((x - 0.12f) / 0.06f, 2.0f)), -78.0f, -2.0f);
                const float mid  = clampf(lr + 0.9f, -78.0f, -2.0f);
                const float side = clampf(state.isMonoCheckEnabled() ? -76.0f : (lr - 9.5f + 3.0f * x), -78.0f, -4.0f);

                sp.referenceDb[static_cast<size_t>(i)] = ref;
                sp.liveDbLR[static_cast<size_t>(i)]    = lr;
                sp.liveDbMid[static_cast<size_t>(i)]   = mid;
                sp.liveDbSide[static_cast<size_t>(i)]  = side;
                sp.peakTraceDb[static_cast<size_t>(i)] = std::max(sp.peakTraceDb[static_cast<size_t>(i)] - 0.12f, lr);
            }
            frozenSpectrumSnapshot = currentSnapshot;
            hasFrozenSpectrum = true;
        }
        else if (hasFrozenSpectrum)
        {
            currentSnapshot.spectrum = frozenSpectrumSnapshot.spectrum;
        }

        rebuildAlerts(state);
    }

    void DemoDataGenerator::rebuildAlerts(const SessionState& state)
    {
        currentSnapshot.alerts.clear();
        const auto& cfg = state.getAlertSettings();
        const auto& target = state.getActiveTarget();

        if (!currentSnapshot.loudness.hasValidData)
            return;

        if (cfg.warnLoudnessOutOfRange)
        {
            const float diff = currentSnapshot.loudness.shortTermLufs - target.targetLufs;
            AlertSeverity sev = AlertSeverity::Ok;
            std::string detail = "En objetivo";
            if (std::abs(diff) > target.lufsToleranceLu)
            {
                sev = diff > target.lufsToleranceLu ? AlertSeverity::Error : AlertSeverity::Warning;
                detail = diff > 0.0f ? "Sobre objetivo" : "Bajo objetivo";
            }
            currentSnapshot.alerts.push_back({ "LUFS", "Loudness", detail, sev });
        }

        if (cfg.warnTruePeakExceeded)
        {
            const bool over = currentSnapshot.peaks.truePeakMax > target.truePeakLimitDb;
            currentSnapshot.alerts.push_back({
                "TP", "True Peak",
                over ? "Limite excedido" : "Dentro de limite",
                over ? AlertSeverity::Error : AlertSeverity::Ok
            });
        }

        if (cfg.warnClipping)
        {
            const bool clip = currentSnapshot.peaks.isClipping || currentSnapshot.peaks.clipCount > 0;
            currentSnapshot.alerts.push_back({
                "CLIP", "Clipping",
                clip ? "Clips detectados" : "Sin clips",
                clip ? AlertSeverity::Error : AlertSeverity::Ok
            });
        }

        if (cfg.warnTonalOutOfRange)
        {
            bool anyError = false;
            bool anyWarn = false;
            for (const auto& b : currentSnapshot.tonal.bands)
            {
                if (b.status == AlertSeverity::Error) anyError = true;
                else if (b.status == AlertSeverity::Warning) anyWarn = true;
            }
            currentSnapshot.alerts.push_back({
                "TONE", "Balance tonal",
                currentSnapshot.tonal.diagnosticBanner,
                anyError ? AlertSeverity::Error : (anyWarn ? AlertSeverity::Warning : AlertSeverity::Ok)
            });
        }

        if (cfg.warnCorrelationIssues)
        {
            const float c = currentSnapshot.stereo.correlation;
            AlertSeverity sev = AlertSeverity::Ok;
            std::string detail = "Fase estable";
            if (c < 0.0f) { sev = AlertSeverity::Error; detail = "Riesgo de fase"; }
            else if (c < target.minCorrelation) { sev = AlertSeverity::Warning; detail = "Correlacion baja"; }
            currentSnapshot.alerts.push_back({ "CORR", "Correlacion", detail, sev });
        }

        if (cfg.warnMonoRisk)
        {
            const bool ok = currentSnapshot.stereo.monoCompatible;
            currentSnapshot.alerts.push_back({
                "MONO", "Compat. Mono",
                ok ? "Compatible" : "Riesgo de cancelacion",
                ok ? AlertSeverity::Ok : AlertSeverity::Warning
            });
        }
    }
} // namespace CrayLdr
