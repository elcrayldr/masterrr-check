#pragma once

#include "AnalysisData.h"
#include "SessionState.h"

namespace CrayLdr
{
    /**
     * Phase 1 DEMO data generator.
     * Clearly marks AnalysisSnapshot::isSimulated = true so simulated values
     * are never mistaken for real DSP measurements.
     */
    class DemoDataGenerator
    {
    public:
        DemoDataGenerator();

        void reset();
        void advance(double deltaSeconds, const SessionState& state);
        const AnalysisSnapshot& getSnapshot() const noexcept { return currentSnapshot; }

    private:
        void rebuildAlerts(const SessionState& state);

        double phaseSeconds = 0.0;
        double historyTimer = 0.0;
        AnalysisSnapshot currentSnapshot;
        AnalysisSnapshot frozenSpectrumSnapshot;
        bool hasFrozenSpectrum = false;
    };
} // namespace CrayLdr
