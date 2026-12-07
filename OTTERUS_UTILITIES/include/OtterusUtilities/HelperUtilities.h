#pragma once
#include <string>

namespace otterus_utils
{

    struct Canvas
    {
        int width{ 640 }, height{ 480 }, tileWidth{ 16 }, tileHeight{ 16 };
    };

    struct SpriteLayerParams
    {
        std::string layerName{ "NewLayer" };
        bool visible{ true };
    };

}