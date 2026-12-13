#include "Presets.h"

namespace CrayLdr
{
    const std::vector<TargetProfile>& Presets::getFactoryProfiles()
    {
        static const std::vector<TargetProfile> kProfiles =
        {
            {
                "Streaming",
                -14.0f, 1.0f, -1.0f, 0.25f,
                { 3.5f, 3.0f, 3.0f, 3.5f },
                "Referencia orientativa para plataformas de streaming."
            },
            {
                "Reggaeton",
                -8.5f, 1.0f, -0.5f, 0.35f,
                { 3.5f, 3.0f, 3.0f, 3.5f },
                "Referencia orientativa para masters urbanos con graves presentes."
            },
            {
                "Trap",
                -9.0f, 1.2f, -0.5f, 0.30f,
                { 4.0f, 3.0f, 3.0f, 3.5f },
                "Referencia orientativa para subgraves profundos y transitorios secos."
            },
            {
                "Hip-Hop / Boom Bap",
                -10.5f, 1.2f, -0.8f, 0.30f,
                { 3.5f, 3.0f, 3.0f, 3.5f },
                "Referencia orientativa para pegada de bateria y medios calidos."
            },
            {
                "Pop",
                -9.5f, 1.0f, -0.8f, 0.25f,
                { 3.0f, 2.8f, 3.0f, 3.2f },
                "Referencia orientativa equilibrada orientada a radio y plataformas."
            },
            {
                "Personalizado",
                -11.0f, 1.0f, -1.0f, 0.20f,
                { 3.5f, 3.0f, 3.0f, 3.5f },
                "Perfil editable por el usuario."
            }
        };

        return kProfiles;
    }
} // namespace CrayLdr
