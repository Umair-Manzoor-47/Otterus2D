#pragma once
#include "Core/ECS/Entity.h"
#include "Core/Scene/SceneData.h"
#include "editor/utilities/EditorUtilities.h"
#include "OtterusUtilities/AssetUID.h"
#include <Rendering/Essentials/SceneLighting.h>

namespace otterus_editor
{
    class SceneObject
    {
    private:
        otterus_core::ECS::Registry m_Registry, m_RuntimeRegistry;
        std::string m_SceneName;
        std::string m_FilePath;
        otterus_utils::AssetUID m_SceneUID{ otterus_utils::INVALID_UID };
        otterus_core::SceneData m_SceneData;

    public:
        SceneObject(const std::string& sceneName);
        ~SceneObject();

        void CopySceneToRuntime();
        void ClearRuntime();

        inline otterus_core::SceneData& GetSceneData() { return m_SceneData; }
        inline const otterus_core::SceneData& GetSceneData() const { return m_SceneData; }

        inline Canvas& GetCanvas() { return m_SceneData.canvas; }
        inline const Canvas& GetCanvas() const { return m_SceneData.canvas; }
        inline otterus_rendering::SceneLighting& GetLighting() { return m_SceneData.lighting; }
        inline const otterus_rendering::SceneLighting& GetLighting() const { return m_SceneData.lighting; }
        otterus_rendering::SceneLighting* GetRuntimeLighting();

        inline const std::string& GetName() const { return m_SceneName; }
        inline void SetName(const std::string& sceneName) { m_SceneName = sceneName; }
        inline const std::string& GetFilePath() const { return m_FilePath; }
        inline void SetFilePath(const std::string& filePath) { m_FilePath = filePath; }
        inline bool HasFilePath() const { return !m_FilePath.empty(); }

        inline otterus_utils::AssetUID GetUID() const { return m_SceneUID; }
        inline void SetUID(otterus_utils::AssetUID sceneUID) { m_SceneUID = sceneUID; }

        inline otterus_core::ECS::Registry& GetRegistry() { return m_Registry; }
        inline otterus_core::ECS::Registry* GetRegistryPtr() { return &m_Registry; }
        inline otterus_core::ECS::Registry& GetRuntimeRegistry() { return m_RuntimeRegistry; }

        void AddNewLayer();
        bool RenameLayer(int index, const std::string& newName);
        inline bool HasTileLayers() const { return !m_SceneData.layerParams.empty(); }
        inline std::vector<otterus_utils::SpriteLayerParams>& GetLayerParams() { return m_SceneData.layerParams; }
        inline const std::vector<otterus_utils::SpriteLayerParams>& GetLayerParams() const { return m_SceneData.layerParams; }
    };
}
