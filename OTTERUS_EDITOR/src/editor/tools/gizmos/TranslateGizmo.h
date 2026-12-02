#pragma once

#include "Gizmo.h"

namespace otterus_editor{
    class TranslateGizmo : public Gizmo
    {
    public:
        TranslateGizmo();

        virtual void Update(Canvas &canvas) override;

        virtual void Draw() override;

    };

}
