#include "SceneObject.h"
#include <algorithm>
#include <fmt/format.h>
#include <Core/ECS/Components/AllComponents.h>
#include <Core/ECS/MetaUtilities.h>
#include <Logger/Logger.h>
#include "OtterusUtilities/HelperUtilities.h"
#include "OtterusUtilities/OtterusUtilities.h"

using namespace otterus_core::ECS;
using namespace entt::literals;

namespace otterus_editor
{
    SceneObject::SceneObject(const std::string& sceneName)
        : m_Registry{}
        , m_RuntimeRegistry{}
        , m_SceneName{sceneName}
        , m_Canvas{}
        , m_Lighting{}
    {}

    SceneObject::~SceneObject()
    {}

    void SceneObject::CopySceneToRuntime()
    {
        auto& registryToCopy = m_Registry.GetRegistry();

        for (auto entityToCopy : registryToCopy.view<entt::entity>(entt::exclude<ScriptComponent>))
        {
            entt::entity newEntity = m_RuntimeRegistry.CreateEntity();

            for (auto&& [id_type, storage] : registryToCopy.storage())
            {
                if (!storage.contains(entityToCopy))
                    continue;
                otterus_core::Utils::InvokeMetaFunction(id_type, "copy_component"_hs,
                    Entity{m_Registry, entityToCopy}, Entity{m_RuntimeRegistry, newEntity});

            }
        }

    }

    void SceneObject::ClearRuntime()
    {
        m_RuntimeRegistry.ClearRegistry();
    }

    otterus_rendering::SceneLighting* SceneObject::GetRuntimeLighting()
    {
        if ( m_RuntimeRegistry.GetRegistry().ctx().contains<std::shared_ptr<otterus_rendering::SceneLighting>>() )
        {
            return m_RuntimeRegistry.GetContext<std::shared_ptr<otterus_rendering::SceneLighting>>().get();
        }
        return nullptr;
    }

    void SceneObject::AddNewLayer()
    {
        // TODO: Generate unique per-scene layer names instead of using a shared static counter.
        static int number{ 0 };
        m_LayerParams.emplace_back(otterus_utils::SpriteLayerParams{ .layerName = fmt::format("NewLayer_{}", number++) });

    }

    bool SceneObject::RenameLayer(int index, const std::string& newName)
    {
        if (index < 0 || index >= static_cast<int>(m_LayerParams.size()))
            return false;

        const std::string trimmed = otterus_utils::Trim(newName);
        if (trimmed.empty())
            return false;

        const bool duplicate = std::ranges::any_of(m_LayerParams, [&](const auto& layer) {
            return &layer != &m_LayerParams[index] && layer.layerName == trimmed;
        });
        if (duplicate)
        {
            OTTERUS_WARN("Layer name [{}] already exists.", trimmed);
            return false;
        }

        m_LayerParams[index].layerName = trimmed;
        return true;
    }
}
