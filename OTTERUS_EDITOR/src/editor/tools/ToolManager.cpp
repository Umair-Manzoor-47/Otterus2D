#include "ToolManager.h"
#include "AbstractTool.h"
#include "CreateTileTool.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/Resources/AssetDatabase.h"
#include "editor/tools/gizmos/Gizmo.h"
#include "RectFillTool.h"
#include "ToolAccessories.h"
#include "editor/utilities/EditorUtilities.h"
#include "gizmos/RotateGizmo.h"
#include "gizmos/ScaleGizmo.h"
#include "gizmos/TranslateGizmo.h"

namespace otterus_editor {
    ToolManager::ToolManager()
        : m_ActiveToolType{ ToolType::NO_TOOL }
        , m_ActiveGizmoType{ GizmoType::NO_GIZMO }
    {
        m_mapTools.emplace( ToolType::CREATE_TILE, std::make_unique<CreateTileTool>() );
        m_mapTools.emplace( ToolType::RECT_FILL_TILE, std::make_unique<RectFillTool>() );
        m_mapGizmos.emplace( GizmoType::TRANSLATE, std::make_unique<TranslateGizmo>() );
        m_mapGizmos.emplace( GizmoType::SCALE, std::make_unique<ScaleGizmo>() );
        m_mapGizmos.emplace( GizmoType::ROTATE, std::make_unique<RotateGizmo>() );
        // TODO: Add other tools as per need

    }

    ToolManager::~ToolManager() {}

    void ToolManager::Update( Canvas& canvas )
    {
        auto activeTool = std::ranges::find_if( m_mapTools, []( const auto& tool ) { return tool.second->IsActivated(); } );
        if ( activeTool != m_mapTools.end() )
            activeTool->second->Update( canvas );

        auto activeGizmo = std::ranges::find_if( m_mapGizmos, []( const auto& gizmo ) { return gizmo.second->IsActivated(); } );
        if ( activeGizmo != m_mapGizmos.end() )
            activeGizmo->second->Update( canvas );
    }

    void ToolManager::SetToolActive( ToolType toolType )
    {
        for ( const auto& [ eType, gizmo ] : m_mapGizmos )
        {
            gizmo->Deactivate();
            gizmo->Hide();
        }
        m_ActiveGizmoType = GizmoType::NO_GIZMO;

        for ( const auto& [ eType, tool ] : m_mapTools )
        {
            if ( eType == toolType )
                tool->Activate();
            else
                tool->Deactivate();
        }

        m_ActiveToolType = toolType;
    }

    void ToolManager::SetActiveGizmo(GizmoType gizmoType) {
        for ( const auto& [ eType, tool ] : m_mapTools )
        {
            tool->Deactivate();
        }
        m_ActiveToolType = ToolType::NO_TOOL;

        for ( const auto& [ eType, gizmo ] : m_mapGizmos ) {
            if ( eType == gizmoType ) {
                gizmo->Activate();
                gizmo->Show();
            }
            else{
                gizmo->Deactivate();
                gizmo->Hide();
            }
        }

        m_ActiveGizmoType = gizmoType;
    }

    bool ToolManager::SetupTools( otterus_core::ECS::Registry* registry, otterus_rendering::Camera2D* camera )
    {
        for ( auto& [ eType, tool ] : m_mapTools )
        {
            if ( !tool->SetupTool( registry, camera ) )
                return false;
        }
        for ( auto& [ eType, gizmo ] : m_mapGizmos )
        {
            if ( !gizmo->SetupTool( registry, camera ) )
                return false;
        }

        return true;
    }

    void ToolManager::ClearToolsSetup()
    {
        for ( auto& [ eType, tool ] : m_mapTools )
            tool->ClearSetup();
        for ( auto& [ eType, gizmo ] : m_mapGizmos )
            gizmo->ClearSetup();
    }

    void ToolManager::SetToolsCurrentTileset( const std::string& tileset )
    {
        if ( tileset.empty() )
            return;

        glm::vec2 tileSize{ 16.f, 16.f };
        if ( const auto record = ASSET_DATABASE().FindByName( otterus_utils::AssetType::TEXTURE, tileset ) )
        {
            if ( record->meta.tileWidth > 0 && record->meta.tileHeight > 0 )
            {
                tileSize.x = static_cast<float>( record->meta.tileWidth );
                tileSize.y = static_cast<float>( record->meta.tileHeight );
            }
        }

        for ( auto& [ eType, tool ] : m_mapTools )
        {
            tool->LoadSpriteTextureData( tileset );
            tool->SetSpriteRect( tileSize );
        }
    }

    void ToolManager::SetTileToolSelection( const std::string& tileset, int startX, int startY,
                                            const glm::vec2& tileSize, int selectionCols, int selectionRows )
    {
        for ( auto& [ eType, tool ] : m_mapTools )
        {
            if ( !tool )
                continue;

            if ( tool->GetSpriteTexture() != tileset ||
                 tool->GetTileData().sprite.width != tileSize.x ||
                 tool->GetTileData().sprite.height != tileSize.y )
            {
                if ( tool->GetSpriteTexture() != tileset )
                    tool->LoadSpriteTextureData( tileset );
                tool->SetSpriteRect( tileSize );
            }

            tool->SetSpriteSelection( startX, startY, selectionCols, selectionRows );
        }
    }

    TileTool* ToolManager::GetActiveTool()
    {
        auto activeTool = std::ranges::find_if( m_mapTools, []( const auto& tool ) { return tool.second->IsActivated(); } );
        if ( activeTool != m_mapTools.end() )
            return activeTool->second.get();

        return nullptr;
    }

    Gizmo * ToolManager::GetActiveGizmo() {
        auto activeGizmo = std::ranges::find_if( m_mapGizmos, []( const auto& gizmo ) { return gizmo.second->IsActivated(); } );
        if ( activeGizmo != m_mapGizmos.end() )
            return activeGizmo->second.get();

        return nullptr;
    }

    AbstractTool* ToolManager::GetActiveToolFromAbstract() {
        if (auto* tool = GetActiveTool())
            return tool;

        if (auto* gizmo = GetActiveGizmo())
            return gizmo;

        return nullptr;
    }

    void ToolManager::SetSelectedEntity(entt::entity entity) {
        for (auto& [gizmoType, gizmo]: m_mapGizmos) {
            gizmo->SetSelectedEntity(entity);
        }
    }
}
