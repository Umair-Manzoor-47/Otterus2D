#pragma once
#include "IDisplay.h"
#include <memory>
#include <string>

#include "glm/vec2.hpp"

namespace otterus_rendering
{
    class Camera2D;
}

namespace otterus_editor
{
    class TilemapDisplay : public IDisplay
    {
    private:
        std::unique_ptr<otterus_rendering::Camera2D> m_pTilemapCam;

    private:
        void RenderTilemap();
        void PanZoomCamera(const glm::vec2& mousePos);

    protected:
        virtual void DrawToolbar() override;

    public:
        TilemapDisplay();
        ~TilemapDisplay() = default;

        virtual void Draw() override;
        virtual void Update() override;
        virtual void OnSceneChanged(const std::shared_ptr<SceneObject>& newScene) override;
    };
}