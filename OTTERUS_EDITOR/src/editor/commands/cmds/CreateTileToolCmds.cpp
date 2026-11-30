#include "CreateTileToolCmds.h"

#include "Core/ECS/Entity.h"
#include "Core/ECS/Registry.h"
#include "Core/ECS/Components/AllComponents.h"

#include "editor/utilities/EditorUtilities.h"
#include "Logger/Logger.h"

namespace otterus_editor
{
    void CreateTileToolAddCmd::undo() {
        if (!Registry || !Tile)
            return;

        auto tileView = Registry->GetRegistry().view<
            otterus_core::ECS::TileComponent,
            otterus_core::ECS::TransformComponent,
            otterus_core::ECS::SpriteComponent>();

        for (auto entity : tileView)
        {
            otterus_core::ECS::Entity tile{ *Registry, entity };
            const auto& transform = tile.GetComponent<otterus_core::ECS::TransformComponent>();
            const auto& sprite = tile.GetComponent<otterus_core::ECS::SpriteComponent>();

            if (transform.position == Tile->transform.position &&
                sprite.layer == Tile->sprite.layer)
            {
                tile.Kill();
                break;
            }
        }
    }

    void CreateTileToolAddCmd::redo() {
        if (!Registry || !Tile)
            return;

        CreateTileEntity(*Registry, *Tile);
    }

    void CreateTileToolRemoveCmd::undo()
    {
        if (!Registry || !Tile)
            return;

        CreateTileEntity(*Registry, *Tile);
    }

    void CreateTileToolRemoveCmd::redo()
    {
        if (!Registry || !Tile)
            return;

        auto tileView = Registry->GetRegistry().view<
            otterus_core::ECS::TileComponent,
            otterus_core::ECS::TransformComponent,
            otterus_core::ECS::SpriteComponent>();

        for (auto entity : tileView)
        {
            otterus_core::ECS::Entity tile{ *Registry, entity };
            const auto& transform = tile.GetComponent<otterus_core::ECS::TransformComponent>();
            const auto& sprite = tile.GetComponent<otterus_core::ECS::SpriteComponent>();

            if (transform.position == Tile->transform.position &&
                sprite.layer == Tile->sprite.layer)
            {
                tile.Kill();
                break;
            }
        }
    }
}
