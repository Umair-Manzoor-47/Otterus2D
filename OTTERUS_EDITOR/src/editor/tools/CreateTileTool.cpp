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

        if ( auto id = CheckForTile( mouseWorldCoords ); id != entt::null )
            return;

        OTTERUS_ASSERT(m_Registry && "The registry must be valid to create an entity.");
        CreateTileEntity(*m_Registry, *m_MouseTile);

        auto createToolAddCmd = UndoableCommands{
            CreateTileToolAddCmd{
                .Registry = SCENE_MANAGER().GetCurrentScene()->GetRegistryPtr(),
                .Tile = std::make_shared<Tile>(*m_MouseTile)
            }
        };

        COMMAND_MANAGER().Execute(createToolAddCmd); 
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

        if ( OutOfBounds() || !IsActivated() || !SpriteValid() || !m_Registry )
            return;

        if ( MouseBtnJustPressed( EMouseButton::LEFT ) || MouseBtnPressed( EMouseButton::LEFT ) )
        {
            CreateNewTile();
        }

        else if ( MouseBtnJustPressed( EMouseButton::RIGHT ) || MouseBtnPressed( EMouseButton::RIGHT ) )
        {
            RemoveTile();
        }
    }

    void CreateTileTool::Draw() {
        if ( !SpriteValid() || !IsActivated() || OutOfBounds() || !m_Camera  )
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
