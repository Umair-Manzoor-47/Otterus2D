#pragma once

namespace otterus_editor
{
    enum class ToolType
    {
        CREATE_TILE = 0,
        RECT_FILL_TILE,

        NO_TOOL
    };

    enum class GizmoType
    {
        TRANSLATE = 0,
        ROTATE,
        SCALE,

        NO_GIZMO
    };
}