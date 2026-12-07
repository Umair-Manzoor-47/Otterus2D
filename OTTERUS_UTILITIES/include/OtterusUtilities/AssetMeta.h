#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include "AssetUID.h"
#include "OtterusUtilities.h"
#include "StringUtilities.h"

namespace otterus_utils
{
    inline constexpr std::string_view SCENE_EXTENSION = ".otscene";

    struct AssetMeta
    {
        AssetUID uid = INVALID_UID;
        AssetType type = AssetType::TEXTURE;
        std::string name;

        // Import settings (used according to type)
        bool pixelArt = true;   // TEXTURE
        bool tileset = false;   // TEXTURE
        int tileWidth = 16;     // TEXTURE (tileset)
        int tileHeight = 16;    // TEXTURE (tileset)
        float fontSize = 32.f;  // FONT
    };

    inline std::string AssetTypeToString(AssetType type)
    {
        switch (type)
        {
            case AssetType::TEXTURE: return "TEXTURE";
            case AssetType::FONT:    return "FONT";
            case AssetType::MUSIC:   return "MUSIC";
            case AssetType::SOUNDFX: return "SOUNDFX";
            case AssetType::SCENE:   return "SCENE";
            default:                 return "NO_TYPE";
        }
    }

    inline bool StringToAssetType(std::string_view text, AssetType& outType)
    {
        if (text == "TEXTURE") { outType = AssetType::TEXTURE; return true; }
        if (text == "FONT")    { outType = AssetType::FONT;    return true; }
        if (text == "MUSIC")   { outType = AssetType::MUSIC;   return true; }
        if (text == "SOUNDFX") { outType = AssetType::SOUNDFX; return true; }
        if (text == "SCENE")   { outType = AssetType::SCENE;   return true; }
        return false;
    }

    inline bool AssetTypeFromPath(const std::filesystem::path& filePath, AssetType& outType)
    {
        const std::string ext = ToLower(filePath.extension().generic_string());

        if (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tga")
            { outType = AssetType::TEXTURE; return true; }
        if (ext == ".ttf" || ext == ".otf")
            { outType = AssetType::FONT; return true; }
        if (ext == ".mp3" || ext == ".ogg")
            { outType = AssetType::MUSIC; return true; }
        if (ext == ".wav")
            { outType = AssetType::SOUNDFX; return true; }
        if (ext == SCENE_EXTENSION)
            { outType = AssetType::SCENE; return true; }

        return false;
    }
}
