#pragma once

#include <vector>
#include <OtterusUtilities/HelperUtilities.h>
#include <Rendering/Essentials/SceneLighting.h>

namespace otterus_core
{
    struct SceneData
    {
        otterus_utils::Canvas canvas{};
        otterus_rendering::SceneLighting lighting{};
        std::vector<otterus_utils::SpriteLayerParams> layerParams{};
    };
}
