#pragma once
#include <map>
#include <memory>
#include <string>
#include <entt/entt.hpp>
#include <glm/glm.hpp>
#include "OtterusUtilities/HelperUtilities.h"

namespace otterus_core::ECS
{
    class Registry;
}

namespace otterus_rendering
{
    class Camera2D;
}

namespace otterus_editor
{
    class AbstractTool;
    using Canvas = otterus_utils::Canvas;
    class TileTool;
    class Gizmo;
    enum class ToolType;
    enum class GizmoType;

    class ToolManager
    {
    private:
        std::map<ToolType, std::unique_ptr<TileTool>> m_mapTools;
        std::map<GizmoType, std::unique_ptr<Gizmo>> m_mapGizmos;

        ToolType m_ActiveToolType;
        GizmoType m_ActiveGizmoType;

    public:
        ToolManager();
        ~ToolManager();

        void Update( Canvas& canvas );

        void SetToolActive( ToolType toolType );
        void SetActiveGizmo( GizmoType gizmoType );
        bool SetupTools( otterus_core::ECS::Registry* registry, otterus_rendering::Camera2D* camera );
        void ClearToolsSetup();
        void SetToolsCurrentTileset( const std::string& tileset );
        void SetTileToolSelection( const std::string& tileset, int startX, int startY,
                                   const glm::vec2& tileSize, int selectionCols, int selectionRows );

        TileTool* GetActiveTool();
        Gizmo* GetActiveGizmo();

        AbstractTool* GetActiveToolFromAbstract();

        void SetSelectedEntity(entt::entity entity);

        inline ToolType GetActiveToolType () const { return m_ActiveToolType; }
        inline GizmoType GetActiveGizmoType () const { return m_ActiveGizmoType; }
    };
}