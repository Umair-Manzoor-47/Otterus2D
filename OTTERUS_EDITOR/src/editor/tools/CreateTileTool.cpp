#include "CreateTileTool.h"
#include "Core/Resources/AssetManager.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/ECS/Components/TransformComponent.h"
#include "Core/ECS/Components/SpriteComponent.h"
#include "Core/ECS/Components/TileComponent.h"
#include "Rendering/Core/Camera2D.h"
#include "Logger/Logger.h"
#include "editor/utilities/EditorUtilities.h"
#include "editor/commands/CommandManager.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"

using namespace otterus_core::ECS;

namespace otterus_editor{

    void CreateTileTool::CreateNewTile()
    {
        const auto& mouseWorldCoords = GetMouseWorldCoords();
        const float stepX = m_MouseTile->sprite.width * m_MouseTile->transform.scale.x;
        const float stepY = m_MouseTile->sprite.height * m_MouseTile->transform.scale.y;
        const int selCols = GetSelectionCols();
        const int selRows = GetSelectionRows();

        OTTERUS_ASSERT(m_Registry && "The registry must be valid to create an entity.");
        std::vector<Tile> createdTiles{};
        createdTiles.reserve(static_cast<size_t>(selCols * selRows));

        for (int row = 0; row < selRows; ++row)
        {
            for (int col = 0; col < selCols; ++col)
            {
                const glm::vec2 tilePos{
                    mouseWorldCoords.x + static_cast<float>(col) * stepX,
                    mouseWorldCoords.y + static_cast<float>(row) * stepY
                };

                if (HasTileInRect(tilePos, glm::vec2{ stepX, stepY }))
                    continue;

                Tile newTile = BuildTileAtSelectionOffset(col, row, tilePos);
                CreateTileEntity(*m_Registry, newTile);
                createdTiles.push_back(std::move(newTile));
            }
        }

        if (createdTiles.size() == 1)
        {
            auto createToolAddCmd = UndoableCommands{
                CreateTileToolAddCmd{
                    .Registry = SCENE_MANAGER().GetCurrentScene()->GetRegistryPtr(),
                    .Tile = std::make_shared<Tile>(createdTiles.front())
                }
            };
            COMMAND_MANAGER().Execute(createToolAddCmd);
        }
        else if (createdTiles.size() > 1)
        {
            auto multiTileAddCmd = UndoableCommands{
                RectToolAddTilesCmd{
                    .Registry = SCENE_MANAGER().GetCurrentScene()->GetRegistryPtr(),
                    .tiles = std::move(createdTiles)
                }
            };
            COMMAND_MANAGER().Execute(multiTileAddCmd);
        } 
    }

    void CreateTileTool::RemoveTile()
    {
        const auto& mouseWorldCoords = GetMouseWorldCoords();

        if ( auto id = CheckForTile( mouseWorldCoords ); id != entt::null )
        {
            Entity tileToRemove{ CreateEntity( id ) };
            Tile removedTile{};
            removedTile.transform = tileToRemove.GetComponent<TransformComponent>();
            removedTile.sprite = tileToRemove.GetComponent<SpriteComponent>();

            if (tileToRemove.HasComponent<BoxColliderComponent>())
            {
                removedTile.hasCollider = true;
                removedTile.boxCollider = tileToRemove.GetComponent<BoxColliderComponent>();
            }
            if (tileToRemove.HasComponent<CircleColliderComponent>())
            {
                removedTile.isCircle = true;
                removedTile.circleCollider = tileToRemove.GetComponent<CircleColliderComponent>();
            }
            if (tileToRemove.HasComponent<AnimationComponent>())
            {
                removedTile.hasAnimation = true;
                removedTile.animation = tileToRemove.GetComponent<AnimationComponent>();
            }
            if (tileToRemove.HasComponent<PhysicsComponent>())
            {
                removedTile.enablePhysics = true;
                removedTile.physics = tileToRemove.GetComponent<PhysicsComponent>();
            }
            tileToRemove.Kill();
            auto createToolRemoveCmd = UndoableCommands{
                CreateTileToolRemoveCmd{
                    .Registry = SCENE_MANAGER().GetCurrentScene()->GetRegistryPtr(),
                    .Tile = std::make_shared<Tile>(removedTile)
                }
            };
            COMMAND_MANAGER().Execute(createToolRemoveCmd);
        }
    }

    CreateTileTool::CreateTileTool()
    : TileTool()
    {}

    void CreateTileTool::Create() {

        if ( !CanDrawOrCreate() || !m_Registry )
            return;

        const bool isMultiTile = GetSelectionCols() > 1 || GetSelectionRows() > 1;
        if ( MouseBtnJustPressed( EMouseButton::LEFT ) ||
             ( !isMultiTile && MouseBtnPressed( EMouseButton::LEFT ) ) )
        {
            CreateNewTile();
        }

        else if ( MouseBtnJustPressed( EMouseButton::RIGHT ) || MouseBtnPressed( EMouseButton::RIGHT ) )
        {
            RemoveTile();
        }
    }

    void CreateTileTool::Draw() {
        if ( !CanDrawOrCreate() || !m_Camera )
            return;

        auto shader = MAIN_REGISTRY().GetAssetManager().GetShader( "basic" );
        if ( !shader )
            return;

        shader->Enable();
        auto camMat = m_Camera->GetCameraMatrix();
        shader->SetUniformMat4( "uProjection", camMat);
        DrawMouseSprite();
        shader->Disable();
    }
}
