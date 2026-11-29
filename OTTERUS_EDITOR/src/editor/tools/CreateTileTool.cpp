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

namespace otterus_editor{

    void CreateTileTool::CreateNewTile()
    {
        const auto& mouseWorldCoords = GetMouseWorldCoords();

        if ( auto id = CheckForTile( mouseWorldCoords ); id != entt::null )
            return;

        otterus_core::ECS::Entity tile{ CreateEntity() };

        tile.AddComponent<otterus_core::ECS::TransformComponent>( m_MouseTile->transform );
        tile.AddComponent<otterus_core::ECS::SpriteComponent>( m_MouseTile->sprite );
        if ( m_MouseTile->hasCollider )
        {
            tile.AddComponent<otterus_core::ECS::BoxColliderComponent>(m_MouseTile->boxCollider);
        }
        if ( m_MouseTile->hasAnimation )
        {
            tile.AddComponent<otterus_core::ECS::AnimationComponent>(m_MouseTile->animation);
        }
        if ( m_MouseTile->enablePhysics )
        {
            tile.AddComponent<otterus_core::ECS::PhysicsComponent>(m_MouseTile->physics);
        }

        tile.AddComponent<otterus_core::ECS::TileComponent>( static_cast<uint32_t>( tile.GetEntity() ) );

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
            otterus_core::ECS::Entity tileToRemove{ CreateEntity( id ) };
            tileToRemove.Kill();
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
