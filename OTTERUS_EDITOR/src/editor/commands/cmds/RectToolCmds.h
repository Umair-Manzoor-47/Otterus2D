#pragma once
#include <vector>

namespace otterus_core::ECS
{
    class Registry;
}

namespace otterus_editor
{
    struct Tile;

    struct RectToolAddTilesCmd
    {
        otterus_core::ECS::Registry* Registry{ nullptr };
        std::vector<Tile> tiles{};

        void undo();
        void redo();
    };

    struct RectToolRemoveTilesCmd
    {
        otterus_core::ECS::Registry* Registry{ nullptr };
        std::vector<Tile> tiles{};

        void undo();
        void redo();
    };

}