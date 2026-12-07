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
        , m_SceneName{ sceneName }
        , m_FilePath{}
        , m_SceneUID{ otterus_utils::INVALID_UID }
        , m_SceneData{}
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
                    Entity{ m_Registry, entityToCopy }, Entity{ m_RuntimeRegistry, newEntity });
            }
        }
    }

    void SceneObject::ClearRuntime()
    {
        m_RuntimeRegistry.ClearRegistry();
    }

    otterus_rendering::SceneLighting* SceneObject::GetRuntimeLighting()
    {
        if (m_RuntimeRegistry.GetRegistry().ctx().contains<std::shared_ptr<otterus_rendering::SceneLighting>>())
        {
            return m_RuntimeRegistry.GetContext<std::shared_ptr<otterus_rendering::SceneLighting>>().get();
        }
        return nullptr;
    }

    void SceneObject::AddNewLayer()
    {
        int suffix = static_cast<int>(m_SceneData.layerParams.size());
        std::string candidate = fmt::format("Layer_{}", suffix);
        while (std::ranges::any_of(m_SceneData.layerParams, [&](const auto& layer) {
            return layer.layerName == candidate;
        }))
        {
            candidate = fmt::format("Layer_{}", ++suffix);
        }
        m_SceneData.layerParams.emplace_back(otterus_utils::SpriteLayerParams{ .layerName = std::move(candidate) });
    }

    bool SceneObject::RenameLayer(int index, const std::string& newName)
    {
        if (index < 0 || index >= static_cast<int>(m_SceneData.layerParams.size()))
            return false;

        const std::string trimmed = otterus_utils::Trim(newName);
        if (trimmed.empty())
            return false;

        const bool duplicate = std::ranges::any_of(m_SceneData.layerParams, [&](const auto& layer) {
            return &layer != &m_SceneData.layerParams[index] && layer.layerName == trimmed;
        });
        if (duplicate)
        {
            OTTERUS_WARN("Layer name [{}] already exists.", trimmed);
            return false;
        }

        m_SceneData.layerParams[index].layerName = trimmed;
        return true;
    }
}
