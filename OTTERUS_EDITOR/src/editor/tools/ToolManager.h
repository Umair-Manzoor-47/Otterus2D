#pragma once
#include <map>
#include <memory>

namespace otterus_editor
{

    struct Canvas;
    class TileTool;
    enum class ToolType;
    enum class GizmoType;

    class ToolManager
    {
    private:
        std::map<ToolType, std::unique_ptr<TileTool>> m_mapTools;

        ToolType m_ActiveToolType;
        GizmoType m_ActiveGizmoType;

    public:
        ToolManager();
        ~ToolManager() = default;

        void Update( Canvas& canvas );

        void SetToolActive( ToolType toolType );
        void SetActiveGizmo( GizmoType gizmoType );

        TileTool* GetActiveTool();

        inline ToolType GetActiveToolType () const { return m_ActiveToolType; }
        inline GizmoType GetActiveGizmoType () const { return m_ActiveGizmoType; }
    };
}