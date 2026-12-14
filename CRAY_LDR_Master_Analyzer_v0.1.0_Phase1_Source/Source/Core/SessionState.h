#pragma once

#include "AnalysisData.h"
#include "Presets.h"

#include <vector>

namespace CrayLdr
{
    struct AlertSettings
    {
        bool warnLoudnessOutOfRange = true;
        bool warnTruePeakExceeded   = true;
        bool warnTonalOutOfRange    = false;
        bool warnCorrelationIssues  = true;
        bool warnMonoRisk           = true;
        bool warnClipping           = true;
    };

    class SessionState
    {
    public:
        SessionState();

        ViewMode getViewMode() const noexcept { return viewMode; }
        void setViewMode(ViewMode mode) noexcept { viewMode = mode; }

        SpectrumMode getSpectrumMode() const noexcept { return spectrumMode; }
        void setSpectrumMode(SpectrumMode mode) noexcept { spectrumMode = mode; }

        int getPresetIndex() const noexcept { return presetIndex; }
        void applyPreset(int index);
        void stepPreset(int delta);

        const TargetProfile& getActiveTarget() const noexcept { return activeTarget; }
        TargetProfile& getMutableTarget() noexcept { return activeTarget; }

        bool isHoldEnabled() const noexcept { return holdEnabled; }
        void setHoldEnabled(bool enabled) noexcept { holdEnabled = enabled; }

        bool isMonoCheckEnabled() const noexcept { return monoCheckEnabled; }
        void setMonoCheckEnabled(bool enabled) noexcept { monoCheckEnabled = enabled; }

        bool isReferenceVisible() const noexcept { return referenceVisible; }
        void setReferenceVisible(bool visible) noexcept { referenceVisible = visible; }

        bool isSpectrumFrozen() const noexcept { return spectrumFrozen; }
        void setSpectrumFrozen(bool frozen) noexcept { spectrumFrozen = frozen; }

        bool isHistoryOpen() const noexcept { return historyOpen; }
        void setHistoryOpen(bool open) noexcept { historyOpen = open; }

        bool isSettingsOpen() const noexcept { return settingsOpen; }
        void setSettingsOpen(bool open) noexcept { settingsOpen = open; }

        bool isUseSpanish() const noexcept { return useSpanish; }
        void setUseSpanish(bool es) noexcept { useSpanish = es; }

        AlertSettings& getAlertSettings() noexcept { return alertSettings; }
        const AlertSettings& getAlertSettings() const noexcept { return alertSettings; }

        const std::vector<HistoryEntry>& getHistory() const noexcept { return history; }
        void pushHistoryEntry(const HistoryEntry& entry);
        void clearHistory();

        void resetSession();

    private:
        ViewMode      viewMode         = ViewMode::Standard;
        SpectrumMode  spectrumMode     = SpectrumMode::LR;
        int           presetIndex      = 0;
        TargetProfile activeTarget;
        bool          holdEnabled      = false;
        bool          monoCheckEnabled = false;
        bool          referenceVisible = false;
        bool          spectrumFrozen   = false;
        bool          historyOpen      = false;
        bool          settingsOpen     = false;
        bool          useSpanish       = true;
        AlertSettings alertSettings;
        std::vector<HistoryEntry> history;
    };
} // namespace CrayLdr
