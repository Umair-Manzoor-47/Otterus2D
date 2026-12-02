#pragma once
#include "editor/tools/AbstractTool.h"
#include <memory>
#include <entt/entt.hpp>

namespace otterus_core::ECS
{
    class Entity;
}

namespace otterus_rendering
{
    class SpriteBatchRenderer;
}
namespace otterus_editor
{
    struct GizmoAxisParams;
    struct Canvas;

    class Gizmo : public AbstractTool
    {
    public:
        Gizmo();
        ~Gizmo();
        Gizmo(const GizmoAxisParams& xAxisParams, const GizmoAxisParams& yAxisParams, bool isOneAxis);

        virtual void Update(Canvas& canvas) override;
        virtual void Draw();

        void SetSelectedEntity( entt::entity entity);
        void Hide();
        void Show();

        inline bool OverGizmo() const { return false; }

    protected:
        void Init(const std::string& xAxisTextureName, const std::string& yAxisTextureName);
        virtual void ExamineMousePosition() override;

        float GetDeltaX();
        float GetDeltaY();

        void SetGizmoPosition(otterus_core::ECS::Entity& entity);
    protected:
        std::unique_ptr<GizmoAxisParams> m_XAxisParams;
        std::unique_ptr<GizmoAxisParams> m_YAxisParams;
        std::unique_ptr<otterus_rendering::SpriteBatchRenderer> m_BatchRenderer;

        entt::entity m_SelectedEntity;
        glm::vec2 m_LastMousePos;

        bool m_OverXAxis;
        bool m_OverYAxis;
        bool m_HoldingX;
        bool m_HoldingY;
        bool m_Hidden;
        bool m_OnlyOneAxis;
    private:
    };
}