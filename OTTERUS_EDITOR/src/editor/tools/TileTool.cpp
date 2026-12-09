#include "TileTool.h"
#include "Logger/Logger.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include "editor/utilities/EditorUtilities.h"
#include "Core/CoreUtilities/CoreUtilities.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/Resources/AssetManager.h"
#include "Rendering/Core/BatchRenderer.h"
#include "Rendering/Core/Camera2D.h"

constexpr int MOUSE_SPRITE_LAYER = 10;

using namespace otterus_core::ECS;

namespace otterus_editor
{
    uint32_t TileTool::CheckForTile(const glm::vec2& position)
    {
        if ( !m_Registry )
            return entt::null;

        auto tileView = m_Registry->GetRegistry().view<TileComponent, TransformComponent>();

        for ( auto entity : tileView )
        {
            Entity tile{ *m_Registry, entity };
            const auto& transform = tile.GetComponent<TransformComponent>();
            const auto& sprite = tile.GetComponent<SpriteComponent>();

            if ( position.x >= transform.position.x &&
                 position.x < transform.position.x + sprite.width * transform.scale.x &&
                 position.y >= transform.position.y &&
                 position.y < transform.position.y + sprite.height * transform.scale.y &&
                 m_MouseTile->sprite.layer == sprite.layer )
            {
                return static_cast<uint32_t>( entity );
            }
        }

        return entt::null;
    }

    bool TileTool::HasTileInRect(const glm::vec2& position, const glm::vec2& size) const
    {
        if ( !m_Registry )
            return false;

        const float minX = std::min( position.x, position.x + size.x );
        const float maxX = std::max( position.x, position.x + size.x );
        const float minY = std::min( position.y, position.y + size.y );
        const float maxY = std::max( position.y, position.y + size.y );

        auto tileView = m_Registry->GetRegistry().view<TileComponent, TransformComponent, SpriteComponent>();
        for ( auto entity : tileView )
        {
            const auto& transform = tileView.get<TransformComponent>( entity );
            const auto& sprite = tileView.get<SpriteComponent>( entity );
            if ( sprite.layer != m_MouseTile->sprite.layer )
                continue;

            const float tileW = sprite.width * transform.scale.x;
            const float tileH = sprite.height * transform.scale.y;
            const float tMinX = std::min( transform.position.x, transform.position.x + tileW );
            const float tMaxX = std::max( transform.position.x, transform.position.x + tileW );
            const float tMinY = std::min( transform.position.y, transform.position.y + tileH );
            const float tMaxY = std::max( transform.position.y, transform.position.y + tileH );

            if ( minX < tMaxX && maxX > tMinX && minY < tMaxY && maxY > tMinY )
                return true;
        }

        return false;
    }

    Entity TileTool::CreateEntity()
    {
        OTTERUS_ASSERT( m_Registry && "The registry must be valid to create an entity." );
        return Entity{ *m_Registry, "", "" };
    }

    Entity TileTool::CreateEntity(uint32_t id)
    {
        OTTERUS_ASSERT( m_Registry && "The registry must be valid to create an entity." );
        return Entity{ *m_Registry, static_cast<entt::entity>( id ) };
    }

    Tile TileTool::BuildTileAtSelectionOffset(int colOffset, int rowOffset, const glm::vec2& worldPos) const
    {
        Tile tile{ *m_MouseTile };
        tile.transform.position = worldPos;
        tile.sprite.start_x = m_MouseTile->sprite.start_x + colOffset;
        tile.sprite.start_y = m_MouseTile->sprite.start_y + rowOffset;
        tile.sprite.uvs.u = m_MouseTile->sprite.uvs.u + static_cast<float>( colOffset ) * m_MouseTile->sprite.uvs.uv_width;
        tile.sprite.uvs.v = m_MouseTile->sprite.uvs.v + static_cast<float>( rowOffset ) * m_MouseTile->sprite.uvs.uv_height;
        return tile;
    }

    // NOTE: Uses Batch Renderer which is
    //       overkill for a single sprite,
    //       subjected to change later.
    void TileTool::DrawMouseSprite()
    {
        m_BatchRenderer->Begin();
        const auto& sprite = m_MouseTile->sprite;
        const auto& transform = m_MouseTile->transform;

        glm::vec4 position{ transform.position.x,
                            transform.position.y,
                            sprite.width * transform.scale.x * static_cast<float>( m_SelectionCols ),
                            sprite.height * transform.scale.y * static_cast<float>( m_SelectionRows ) };

        glm::vec4 uvs{ sprite.uvs.u,
                       sprite.uvs.v,
                       sprite.uvs.uv_width * static_cast<float>( m_SelectionCols ),
                       sprite.uvs.uv_height * static_cast<float>( m_SelectionRows ) };

        const auto texture = MAIN_REGISTRY().GetAssetManager().GetTexture( sprite.texture_name );
        if ( texture )
            m_BatchRenderer->AddSprite(
                position, uvs, texture->GetID(), MOUSE_SPRITE_LAYER, glm::mat4{ 1.f }, sprite.color );

        m_BatchRenderer->End();
        m_BatchRenderer->Render();
    }

    void TileTool::ExamineMousePosition()
    {
        if ( !m_Camera )
            return;

        const auto& mouseWorldPos = GetMouseWorldCoords();
        auto& transform = m_MouseTile->transform;


        bool isOffset{ true };

        if ( m_GridSnap )
        {

            float tileWidth  = m_MouseRect.x * transform.scale.x;
            float tileHeight = m_MouseRect.y * transform.scale.y;
            glm::vec2 mouseGrid{
                mouseWorldPos.x / tileWidth,
                mouseWorldPos.y / tileHeight
            };
            transform.position.x = std::floor( mouseGrid.x ) * tileWidth;
            transform.position.y = std::floor( mouseGrid.y ) * tileHeight;
            m_GridCoords.x = std::floor( mouseGrid.x );
            m_GridCoords.y = std::floor( mouseGrid.y );
            SetMouseWorldCoords( transform.position );

        }
        else
        {
            transform.position = isOffset ? mouseWorldPos - m_MouseRect * 0.5f : mouseWorldPos;
        }
    }

    TileTool::TileTool()
    : AbstractTool()
    , m_MouseRect{ 16.f }
    , m_GridCoords{ 0.f }
    , m_GridSnap{ true }
    , m_BatchRenderer{ std::make_shared<otterus_rendering::SpriteBatchRenderer>() }
    , m_MouseTile{ std::make_shared<Tile>() }
    {}

    void TileTool::Update(Canvas& canvas)
    {
        AbstractTool::Update(canvas);
        ExamineMousePosition();
    }

    void TileTool::ClearMouseTextureData()
    {
        m_MouseTile->sprite = SpriteComponent{};
        m_SelectionCols = 1;
        m_SelectionRows = 1;
    }

    void TileTool::LoadSpriteTextureData(const std::string& textureName)
    {
        m_SelectionCols = 1;
        m_SelectionRows = 1;
        m_MouseTile->sprite = SpriteComponent{
            .width = m_MouseRect.x,
            .height = m_MouseRect.y,
            .color = otterus_rendering::Color{ 255, 255, 255, 255 },
            .start_x = 0,
            .start_y = 0,
            .texture_name = textureName,
            .layer = 0,
        };

        auto texture = MAIN_REGISTRY().GetAssetManager().GetTexture( textureName );
        OTTERUS_ASSERT( texture && "Texture must exist" );
        m_MouseTile->sprite.generate_uvs( texture->GetWidth(), texture->GetHeight() );
    }

    const std::string& TileTool::GetSpriteTexture() const
    {
        return m_MouseTile->sprite.texture_name;
    }

    void TileTool::SetSpriteSelection(int startX, int startY, int selectionCols, int selectionRows)
    {
        if ( m_MouseTile->sprite.texture_name.empty() )
            return;

        const auto texture = MAIN_REGISTRY().GetAssetManager().GetTexture( m_MouseTile->sprite.texture_name );
        if ( !texture )
            return;

        m_SelectionCols = std::max( 1, selectionCols );
        m_SelectionRows = std::max( 1, selectionRows );

        auto& sprite = m_MouseTile->sprite;
        sprite.start_x = startX;
        sprite.start_y = startY;
        otterus_core::GenerateUVs( sprite, texture->GetWidth(), texture->GetHeight() );
    }

    void TileTool::SetSpriteRect(const glm::vec2& spriteRect)
    {
        if ( m_MouseTile->sprite.texture_name.empty() )
            return;

        m_MouseRect = spriteRect;
        m_SelectionCols = 1;
        m_SelectionRows = 1;
        auto& sprite = m_MouseTile->sprite;
        sprite.width = m_MouseRect.x;
        sprite.height = m_MouseRect.y;

        auto texture = MAIN_REGISTRY().GetAssetManager().GetTexture( sprite.texture_name );
        OTTERUS_ASSERT( texture && "Texture Must exist." );
        sprite.generate_uvs( texture->GetWidth(), texture->GetHeight() );
    }

    const bool TileTool::SpriteValid() const
    {
        return !m_MouseTile->sprite.texture_name.empty();
    }

    const bool TileTool::CanDrawOrCreate() const
    {
        const auto currentScene = SCENE_MANAGER().GetCurrentScene();
        return IsActivated() && !OutOfBounds() && IsOverTilemapWindow() && SpriteValid() &&
               currentScene && currentScene->HasTileLayers();
    }
}
