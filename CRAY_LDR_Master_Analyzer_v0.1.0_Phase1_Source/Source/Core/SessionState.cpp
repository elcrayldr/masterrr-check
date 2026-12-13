#include "SessionState.h"

#include <algorithm>

namespace CrayLdr
{
    SessionState::SessionState()
    {
        applyPreset(Presets::getDefaultIndex());
    }

    void SessionState::applyPreset(int index)
    {
        const auto& profiles = Presets::getFactoryProfiles();
        if (profiles.empty())
            return;

        presetIndex = std::clamp(index, 0, static_cast<int>(profiles.size()) - 1);
        activeTarget = profiles[static_cast<size_t>(presetIndex)];
    }

    void SessionState::stepPreset(int delta)
    {
        const auto& profiles = Presets::getFactoryProfiles();
        if (profiles.empty())
            return;

        const int count = static_cast<int>(profiles.size());
        int next = (presetIndex + delta) % count;
        if (next < 0)
            next += count;
        applyPreset(next);
    }

    void SessionState::pushHistoryEntry(const HistoryEntry& entry)
    {
        history.insert(history.begin(), entry);
        if (history.size() > 64)
            history.resize(64);
    }

    void SessionState::clearHistory()
    {
        history.clear();
    }

    void SessionState::resetSession()
    {
        holdEnabled = false;
        monoCheckEnabled = false;
        spectrumFrozen = false;
        clearHistory();
    }
} // namespace CrayLdr
