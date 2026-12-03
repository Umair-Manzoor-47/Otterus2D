#pragma once
#include "editor/tools/gizmos/Gizmo.h"

namespace otterus_editor
{
    class ScaleGizmo : public Gizmo
    {
    public:
        ScaleGizmo();

        virtual void Update(Canvas &canvas) override;

        virtual void Draw() override;
    };

}
