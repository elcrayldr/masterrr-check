#pragma once

#include <array>
#include <string>
#include <vector>

namespace CrayLdr
{
    struct TargetProfile
    {
        std::string name;
        float targetLufs      = -14.0f;
        float lufsToleranceLu = 1.0f;
        float truePeakLimitDb = -1.0f;
        float minCorrelation  = 0.25f;
        std::array<float, 4> tonalToleranceDb = { 3.5f, 3.0f, 3.0f, 3.5f };
        std::string description;
    };

    class Presets
    {
    public:
        static const std::vector<TargetProfile>& getFactoryProfiles();
        static int getDefaultIndex() noexcept { return 0; }
    };
} // namespace CrayLdr
