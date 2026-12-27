#pragma once

#include "IDisplay.h"
#include "BuildModal.h"

namespace otterus_editor
{
    class MenuDisplay: public IDisplay
    {
    private:
        BuildModal m_BuildModal{};

    public:
        MenuDisplay() = default;
        virtual ~MenuDisplay() = default;

        virtual void Draw() override;
    };

}