#include "ToolManager.h"
#include "CreateTileTool.h"
#include "RectFillTool.h"
#include "ToolAccessories.h"

namespace otterus_editor {
    ToolManager::ToolManager()
        : m_ActiveToolType{ ToolType::NO_TOOL }
        , m_ActiveGizmoType{ GizmoType::NO_GIZMO }
    {
        m_mapTools.emplace( ToolType::CREATE_TILE, std::make_unique<CreateTileTool>() );
        m_mapTools.emplace( ToolType::RECT_FILL_TILE, std::make_unique<RectFillTool>() );
        // TODO: Add other tools as per need

    }

    void ToolManager::Update( Canvas& canvas )
    {
        auto activeTool = std::ranges::find_if( m_mapTools, []( const auto& tool ) { return tool.second->IsActivated(); } );
        if ( activeTool != m_mapTools.end() )
            activeTool->second->Update( canvas );
    }

    void ToolManager::SetToolActive( ToolType toolType )
    {
        // TODO: Deactivate Gizmo from the Gizmo Map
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

        // TODO: Activate Gizmo from the Gizmo Map

        m_ActiveGizmoType = gizmoType;
    }

    bool ToolManager::SetupTools( otterus_core::ECS::Registry* registry, otterus_rendering::Camera2D* camera )
    {
        for ( auto& [ eType, tool ] : m_mapTools )
        {
            if ( !tool->SetupTool( registry, camera ) )
                return false;
        }

        return true;
    }

    void ToolManager::SetToolsCurrentTileset( const std::string& tileset )
    {
        if ( tileset.empty() )
            return;

        for ( auto& [ eType, tool ] : m_mapTools )
        {
            tool->LoadSpriteTextureData( tileset );
        }
    }

    void ToolManager::SetTileToolStartCoords( int x, int y )
    {
        for ( auto& [ eType, tool ] : m_mapTools )
        {
            tool->SetSpriteUVs( x, y );
        }
    }

    TileTool* ToolManager::GetActiveTool()
    {
        auto activeTool = std::ranges::find_if( m_mapTools, []( const auto& tool ) { return tool.second->IsActivated(); } );
        if ( activeTool != m_mapTools.end() )
            return activeTool->second.get();

        return nullptr;
    }
}
