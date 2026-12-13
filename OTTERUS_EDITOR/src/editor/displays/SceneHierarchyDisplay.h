#pragma once
#include "IDisplay.h"
#include <memory>
#include <vector>
#include <imgui.h>

namespace otterus_core::ECS {
    class Entity;
}

namespace otterus_editor{
    class SceneHierarchyDisplay : public IDisplay
    {
    private:
        std::shared_ptr<otterus_core::ECS::Entity> m_SelectedEntity {nullptr};
        std::vector<std::shared_ptr<otterus_core::ECS::Entity>> m_SelectedEntities;
        ImGuiTextFilter m_TextFilter;
        bool m_AddComponent{false};
        bool m_DeleteSelected{false};
    private:
        bool OpenTreeNode(otterus_core::ECS::Entity& entity);
        bool AddComponent(otterus_core::ECS::Entity& entity, bool* addComponent );
        void DeleteSelectedEntities();

        void DrawGameObjectDetails();
        void DrawEntityComponents();

    public:
        SceneHierarchyDisplay();
        ~SceneHierarchyDisplay();

        virtual void Update() override;
        virtual void Draw() override;
        virtual void OnSceneChanged(const std::shared_ptr<SceneObject>& newScene) override;
    };

}
