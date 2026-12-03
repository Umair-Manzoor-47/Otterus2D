#pragma once
#include "editor/tools/gizmos/Gizmo.h"

namespace otterus_editor
{
    class RotateGizmo : public Gizmo
    {
    public:
        RotateGizmo();

        virtual void Update(Canvas &canvas) override;

        virtual void Draw() override;
    };

}
