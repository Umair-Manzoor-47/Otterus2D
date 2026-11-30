#pragma once
#include <memory>

namespace otterus_core::ECS{
    class Registry;
}

namespace otterus_editor{
    struct Tile;

    struct CreateTileToolAddCmd {
        otterus_core::ECS::Registry* Registry{nullptr};
        std::shared_ptr<Tile> Tile{nullptr};

        void undo();
        void redo();
    };

    struct CreateTileToolRemoveCmd {
        otterus_core::ECS::Registry* Registry{nullptr};
        std::shared_ptr<Tile> Tile{nullptr};

        void undo();
        void redo();
    };
}
