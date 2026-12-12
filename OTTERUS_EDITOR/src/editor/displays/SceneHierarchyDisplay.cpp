#include "SceneHierarchyDisplay.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/ECS/Entity.h"
#include "Core/ECS/Components/AllComponents.h"
#include "Core/ECS/MetaUtilities.h"
#include "editor/utilities/ImGuiUtils.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/Fonts/IconsFontAwesome5.h"
#include <algorithm>
#include "editor/tools/ToolManager.h"

using namespace otterus_core::ECS;
using namespace entt::literals;

namespace otterus_editor{

    auto create_entity = [](SceneObject& currentScene) {
        Entity newEntity{ currentScene.GetRegistry(), "GameObject", "" };
        newEntity.AddComponent<TransformComponent>();
    };

    bool SceneHierarchyDisplay::OpenTreeNode(Entity &entity) {

        auto& name = entity.GetName();
        const char* displayName = name.empty() ? "GameObject" : name.c_str();

        ImGui::PushID(static_cast<int32_t>(entity.GetEntity()));

        ImGuiTreeNodeFlags treenNodeFlags = ImGuiTreeNodeFlags_DefaultOpen | ImGuiTreeNodeFlags_FramePadding |
            ImGuiTreeNodeFlags_OpenOnArrow | ImGuiTreeNodeFlags_SpanAvailWidth;

        const bool isSelected = std::ranges::any_of(m_SelectedEntities, [&](const auto& selected) {
            return selected && selected->GetEntity() == entity.GetEntity();
        }) || (m_SelectedEntity && m_SelectedEntity->GetEntity() == entity.GetEntity());

        if (isSelected)
            treenNodeFlags |= ImGuiTreeNodeFlags_Selected;
        bool treeNodeOpen { false };

        treeNodeOpen = ImGui::TreeNodeEx(displayName, treenNodeFlags);

        if (ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
            auto& registry = SCENE_MANAGER().GetCurrentScene()->GetRegistry();
            const auto& io = ImGui::GetIO();

            if (io.KeyShift && m_SelectedEntity) {
                const entt::entity anchor = m_SelectedEntity->GetEntity();
                const entt::entity target = entity.GetEntity();
                Entity anchorEnt{ registry, anchor };
                const auto& anchorName = anchorEnt.GetName();
                const char* anchorDisplayName = anchorName.empty() ? "GameObject" : anchorName.c_str();

                if (m_TextFilter.PassFilter(anchorDisplayName)) {
                    if (!io.KeyCtrl)
                        m_SelectedEntities.clear();

                    auto view = registry.GetRegistry().view<entt::entity>(entt::exclude<ScriptComponent, TileComponent>);
                    bool inRange = false;
                    for (auto e : view) {
                        Entity ent{ registry, e };
                        const auto& entName = ent.GetName();
                        const char* entDisplayName = entName.empty() ? "GameObject" : entName.c_str();
                        if (!m_TextFilter.PassFilter(entDisplayName))
                            continue;

                        const bool isEndpoint = (e == anchor || e == target);
                        if (isEndpoint && anchor != target)
                            inRange = !inRange;

                        if (inRange || isEndpoint) {
                            const bool alreadySelected = std::ranges::any_of(m_SelectedEntities, [e](const auto& s) {
                                return s && s->GetEntity() == e;
                            });
                            if (!alreadySelected)
                                m_SelectedEntities.push_back(std::make_shared<Entity>(registry, e));
                        }
                    }
                } else {
                    auto selected = std::make_shared<Entity>(registry, entity.GetEntity());
                    m_SelectedEntity = selected;
                    m_SelectedEntities = { selected };
                }
            } else if (io.KeyCtrl) {
                auto it = std::ranges::find_if(m_SelectedEntities, [&](const auto& selected) {
                    return selected && selected->GetEntity() == entity.GetEntity();
                });

                if (it != m_SelectedEntities.end()) {
                    m_SelectedEntities.erase(it);
                    if (m_SelectedEntity && m_SelectedEntity->GetEntity() == entity.GetEntity())
                        m_SelectedEntity = m_SelectedEntities.empty() ? nullptr : m_SelectedEntities.back();
                } else {
                    auto selected = std::make_shared<Entity>(registry, entity.GetEntity());
                    m_SelectedEntities.push_back(selected);
                    m_SelectedEntity = selected;
                }
            } else {
                auto selected = std::make_shared<Entity>(registry, entity.GetEntity());
                m_SelectedEntity = selected;
                m_SelectedEntities = { selected };
            }

            TOOL_MANAGER().SetSelectedEntity(m_SelectedEntity ? m_SelectedEntity->GetEntity() : entt::null);
        } else if (ImGui::IsItemClicked(ImGuiMouseButton_Right) && !isSelected) {
            auto selected = std::make_shared<Entity>(SCENE_MANAGER().GetCurrentScene()->GetRegistry(), entity.GetEntity());
            m_SelectedEntity = selected;
            m_SelectedEntities = { selected };
            TOOL_MANAGER().SetSelectedEntity(entity.GetEntity());
        }

        if (ImGui::BeginPopupContextItem()) {
            if (ImGui::Selectable(m_SelectedEntities.size() > 1 ? "Delete Selected Game Objects" : "Delete Game Object"))
                m_DeleteSelected = true;

            ImGui::EndPopup();
        }

        ImGui::PopID();
        return treeNodeOpen;

    }

    bool SceneHierarchyDisplay::AddComponent(Entity &entity, bool *addComponent) {

        if (!addComponent)
            return false;

        if (addComponent && *addComponent)
            ImGui::OpenPopup("Add Component");

        if (ImGui::BeginPopupModal("Add Component"))
        {
            auto& registry = entity.GetRegistry();

            std::map<entt::id_type, std::string> componentsMap;

            for (auto&& [id, type] : entt::resolve())
            {
                const auto& info = type.info();
                auto pos = info.name().find_last_of(':')+1;
                auto name = info.name().substr(pos);
                componentsMap[id] = std::string{ name };
            }

            static std::string componentStr{ "" };
            static std::string componentStrPrev{ "" };
            static entt::id_type id_type{0};
            static bool hasError{false};

            if (ImGui::BeginCombo("Choose Component", componentStr.c_str()))
            {
                for (auto& [id, name] : componentsMap)
                {
                    if (ImGui::Selectable(name.c_str(), name == componentStr))
                    {
                        componentStr = name;
                        id_type = id;
                    }
                }
                ImGui::EndCombo();
            }

            if (componentStr != componentStrPrev)
            {
                componentStrPrev = componentStr;
                hasError = false;
            }

            if (hasError)
            {
                ImGui::TextColored(THEME_TOKENS().errorColor, "%s",
                    fmt::format("Game Object already has [{}].", componentStr).c_str());
            }

            if (ImGui::Button("Add"))
            {
                if (!componentStr.empty())
                {
                    for (auto&& [id, storage] : registry.storage())
                    {
                        if (id != id_type)
                            continue;
                        if (storage.contains(entity.GetEntity()))
                        {
                            hasError = true;
                            OTTERUS_ERROR("Entity already has the component [{}].", componentStr);
                            break;
                        }
                        // No need to throw since component is not associated with entity yet
                        break;
                    }
                }

                if (!hasError && id_type != 0)
                {
                    auto&& storage = registry.storage(id_type);
                    if (!storage)
                    {
                        const auto addComponentDefault =
                            otterus_core::Utils::InvokeMetaFunction(id_type, "add_component_default"_hs, entity);
                        if (addComponentDefault)
                        {
                            *addComponent = false;
                            ImGui::CloseCurrentPopup();
                        }
                        else
                        {
                            OTTERUS_ASSERT(addComponentDefault && "Failed to add component");
                            hasError = true;

                        }
                    }
                    else
                    {
                        storage->push(entity.GetEntity());
                        *addComponent = false;
                        ImGui::CloseCurrentPopup();
                    }
                }
            }

            ImGui::SameLine();
            if (ImGui::Button("Cancel"))
            {
                hasError = false;
                *addComponent = false;
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }

        return false;
    }

    void SceneHierarchyDisplay::DeleteSelectedEntities() {
        auto currentScene = SCENE_MANAGER().GetCurrentScene();
        if (!currentScene)
            return;

        auto& registry = currentScene->GetRegistry().GetRegistry();
        for (const auto& entity : m_SelectedEntities)
        {
            if (entity && registry.valid(entity->GetEntity()))
                entity->Kill();
        }

        if (m_SelectedEntity && registry.valid(m_SelectedEntity->GetEntity()))
            m_SelectedEntity->Kill();

        m_SelectedEntities.clear();
        m_SelectedEntity.reset();
        m_AddComponent = false;
        m_DeleteSelected = false;
        TOOL_MANAGER().SetSelectedEntity(entt::null);
    }

    void SceneHierarchyDisplay::DrawGameObjectDetails() {
        if (!ImGui::Begin("Inspector")) {
            ImGui::End();
            return;
        }

        if (ImGui::BeginPopupContextWindow()) {
            if (ImGui::Selectable("Add Component"))
                m_AddComponent = true;
            ImGui::EndPopup();
        }

        if (m_SelectedEntity && m_AddComponent)
            AddComponent(*m_SelectedEntity, &m_AddComponent);


        if (m_SelectedEntity)
            DrawEntityComponents();

        ImGui::End();
    }

    void SceneHierarchyDisplay::DrawEntityComponents() {
        if (!m_SelectedEntity)
            return;

        auto& registry = m_SelectedEntity->GetRegistry();
        ImGui::PushID(static_cast<int32_t>(m_SelectedEntity->GetEntity()));

        constexpr entt::id_type idType = entt::type_hash<Identification>::value();
        constexpr entt::id_type transformType = entt::type_hash<TransformComponent>::value();
        constexpr entt::id_type tileType = entt::type_hash<TileComponent>::value();

        // Always draw Identification and Transform first (non-removable)
        for (const entt::id_type fixedId : { idType, transformType })
        {
            if (auto* storage = registry.storage(fixedId); storage && storage->contains(m_SelectedEntity->GetEntity()))
            {
                otterus_core::Utils::InvokeMetaFunction(fixedId, "DrawEntityComponentInfo"_hs, *m_SelectedEntity);
                ImGui::Spacing();
                ImGui::Separator();
            }
        }

        for (const auto&& [id, storage] : registry.storage()) {
            if (!storage.contains(m_SelectedEntity->GetEntity()))
                continue;

            if (id == tileType || id == idType || id == transformType)
                continue;

            const auto drawInfo = otterus_core::Utils::InvokeMetaFunction(id, "DrawEntityComponentInfo"_hs, *m_SelectedEntity);

            if (drawInfo)
            {
                ImGui::PushID(id);
                const float buttonWidth = ImGui::CalcTextSize("Remove Component").x + ImGui::GetStyle().FramePadding.x * 2.0f;
                const float avail = ImGui::GetContentRegionAvail().x;
                if (avail > buttonWidth)
                    ImGui::SetCursorPosX(ImGui::GetCursorPosX() + avail - buttonWidth);
                if (ImGui::SmallButton("Remove Component"))
                {
                    storage.remove(m_SelectedEntity->GetEntity());
                }
                ImGui::PopID();

                ImGui::Spacing();
                ImGui::Separator();
            }
        }

        ImGui::PopID();
    }

    SceneHierarchyDisplay::SceneHierarchyDisplay() {
    }

    SceneHierarchyDisplay::~SceneHierarchyDisplay() {
    }

    void SceneHierarchyDisplay::Update() {
        IDisplay::Update();
    }

    void SceneHierarchyDisplay::OnSceneChanged(const std::shared_ptr<SceneObject>& newScene) {
        m_SelectedEntity.reset();
        m_SelectedEntities.clear();
        m_AddComponent = false;
        m_DeleteSelected = false;
    }

    void SceneHierarchyDisplay::Draw() {

        auto currentScene = SCENE_MANAGER().GetCurrentScene();
        if (ImGui::Begin("Scene Hierarchy") && currentScene) {
            ImGui::Separator();
            ImGui::Spacing();
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted(ICON_FA_SEARCH);
            ImGui::SameLine();

            const float clearBtnReserve = m_TextFilter.IsActive()
                ? (ImGui::CalcTextSize(ICON_FA_TIMES).x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x)
                : 0.0f;
            ImGui::SetNextItemWidth(std::max(60.0f, ImGui::GetContentRegionAvail().x - clearBtnReserve));
            if (ImGui::InputTextWithHint("##search_filter", "Filter...", m_TextFilter.InputBuf, IM_COUNTOF(m_TextFilter.InputBuf)))
            {
                m_TextFilter.Build();
            }
            if (m_TextFilter.IsActive())
            {
                ImGui::SameLine();
                if (ImGui::Button(ICON_FA_TIMES "##clear_hierarchy_filter"))
                {
                    m_TextFilter.Clear();
                }
                ui::ItemTooltip("Clear filter");
            }
            ImGui::Spacing();
            ImGui::Separator();

            auto& registery = currentScene->GetRegistry();
            std::erase_if(m_SelectedEntities, [&](const auto& selected) {
                return !selected || !registery.GetRegistry().valid(selected->GetEntity());
            });
            if (m_SelectedEntity && !registery.GetRegistry().valid(m_SelectedEntity->GetEntity()))
            {
                m_SelectedEntity = m_SelectedEntities.empty() ? nullptr : m_SelectedEntities.back();
                m_AddComponent = false;
                TOOL_MANAGER().SetSelectedEntity(m_SelectedEntity ? m_SelectedEntity->GetEntity() : entt::null);
            }
            auto sceneEntities = registery.GetRegistry().view<entt::entity>(entt::exclude<ScriptComponent, TileComponent>);

            for (auto entity : sceneEntities) {

                Entity ent{registery, entity };
                const auto& name = ent.GetName();
                const char* displayName = name.empty() ? "GameObject" : name.c_str();
                if (!m_TextFilter.PassFilter(displayName))
                    continue;

                if (OpenTreeNode(ent))
                    ImGui::TreePop();
            }

            if (ImGui::IsWindowHovered() && !ImGui::IsAnyItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Left))
            {
                m_SelectedEntity.reset();
                m_SelectedEntities.clear();
                m_AddComponent = false;
                TOOL_MANAGER().SetSelectedEntity(entt::null);
            }

            if (ImGui::BeginPopupContextWindow(nullptr, ImGuiPopupFlags_MouseButtonRight | ImGuiPopupFlags_NoOpenOverItems)) {

                if (ImGui::Selectable("Add New Game Object"))
                    create_entity(*currentScene);

                if (m_SelectedEntity || !m_SelectedEntities.empty())
                {
                    if (ImGui::Selectable(m_SelectedEntities.size() > 1 ? "Delete Selected Game Objects" : "Delete Game Object"))
                        m_DeleteSelected = true;
                }

                ImGui::EndPopup();
            }

            if (ImGui::IsWindowFocused(ImGuiFocusedFlags_RootAndChildWindows) && !ImGui::GetIO().WantTextInput)
            {
                if (ImGui::GetIO().KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_A, false))
                {
                    m_SelectedEntities.clear();
                    for (auto entity : sceneEntities)
                    {
                        Entity ent{ registery, entity };
                        const auto& name = ent.GetName();
                        const char* displayName = name.empty() ? "GameObject" : name.c_str();
                        if (m_TextFilter.PassFilter(displayName))
                            m_SelectedEntities.push_back(std::make_shared<Entity>(registery, entity));
                    }
                    m_SelectedEntity = m_SelectedEntities.empty() ? nullptr : m_SelectedEntities.back();
                    TOOL_MANAGER().SetSelectedEntity(m_SelectedEntity ? m_SelectedEntity->GetEntity() : entt::null);
                }

                if ((m_SelectedEntity || !m_SelectedEntities.empty()) && ImGui::IsKeyPressed(ImGuiKey_Delete, false))
                    m_DeleteSelected = true;
            }

            if (m_DeleteSelected)
                DeleteSelectedEntities();
        }
        ImGui::End();

        DrawGameObjectDetails();
    }
}
