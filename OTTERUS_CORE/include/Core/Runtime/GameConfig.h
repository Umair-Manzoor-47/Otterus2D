#pragma once

#include <string>

namespace otterus_core
{
    struct GameConfig
    {
        static constexpr int MIN_WINDOW_WIDTH = 320;
        static constexpr int MIN_WINDOW_HEIGHT = 240;

        std::string title{ "MyGame" };
        std::string startScene{};
        std::string entryScript{ "assets/scripts/main.lua" };
        std::string assetsRoot{ "assets" };

        int windowWidth{ 1280 };
        int windowHeight{ 720 };
        bool fullscreen{ false };
        bool resizable{ true };
        bool vsync{ true };
    };

    class GameConfigSerializer
    {
    public:
        static bool Save( const std::string& filePath, const GameConfig& config );
        static bool Load( const std::string& filePath, GameConfig& outConfig );
    };
}
