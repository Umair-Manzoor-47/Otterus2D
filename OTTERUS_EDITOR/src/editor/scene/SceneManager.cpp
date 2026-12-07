#include "SceneManager.h"
#include "SceneObject.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/ECS/Components/TileComponent.h"
#include "Core/Loaders/SceneLoader.h"
#include "Core/Loaders/TilemapLoader.h"
#include "Core/Resources/AssetDatabase.h"
#include "OtterusFileSystem/Utilities/PathUtilities.h"
#include "OtterusUtilities/AssetMeta.h"
#include "OtterusUtilities/OtterusUtilities.h"
#include "Logger.h"
#include "editor/commands/CommandManager.h"
#include "editor/displays/IDisplay.h"
#include "editor/tools/TileTool.h"
#include "editor/tools/ToolManager.h"
#include <filesystem>
#include <fmt/format.h>

namespace fs = std::filesystem;

namespace otterus_editor
{
    SceneManager& SceneManager::GetInstance()
    {
        static SceneManager instance{};
        return instance;
    }

    std::string SceneManager::MakeUniqueSceneName(const std::string& baseName) const
    {
        const std::string stem = baseName.empty() ? "Untitled" : baseName;
        if (!m_mapScenes.contains(stem))
            return stem;

        int index = 1;
        while (m_mapScenes.contains(fmt::format("{}_{}", stem, index)))
            ++index;
        return fmt::format("{}_{}", stem, index);
    }

    void SceneManager::NotifySceneChanged(const std::shared_ptr<SceneObject>& newScene)
    {
        GetCommandManager().Clear();
        GetToolManager().SetSelectedEntity(entt::null);
        if (!newScene)
            GetToolManager().ClearToolsSetup();

        auto& mainRegistry = MAIN_REGISTRY();
        if (mainRegistry.HasContext<std::shared_ptr<DisplayHolder>>())
        {
            const auto& displayHolder = mainRegistry.GetContext<std::shared_ptr<DisplayHolder>>();
            if (displayHolder)
            {
                for (const auto& display : displayHolder->displays)
                    display->OnSceneChanged(newScene);
            }
        }
    }

    bool SceneManager::AddScene(const std::string& sceneName)
    {
        if (sceneName.empty())
        {
            OTTERUS_ERROR("Failed to add new scene object - scene name is empty.");
            return false;
        }

        if (m_mapScenes.contains(sceneName))
        {
            OTTERUS_ERROR("Failed to add new scene object - [{}] already exists.", sceneName);
            return false;
        }

        auto [itr, success] = m_mapScenes.emplace(sceneName, std::make_shared<SceneObject>(sceneName));
        return success;
    }

    std::shared_ptr<SceneObject> SceneManager::NewScene(const std::string& baseName)
    {
        const std::string uniqueName = MakeUniqueSceneName(baseName);
        if (!AddScene(uniqueName))
            return nullptr;

        SetCurrentScene(uniqueName);
        return GetScene(uniqueName);
    }

    bool SceneManager::DeleteScene(const std::string& sceneName)
    {
        if (sceneName.empty())
        {
            OTTERUS_ERROR("Failed to delete scene - scene name is empty.");
            return false;
        }

        auto sceneItr = m_mapScenes.find(sceneName);
        if (sceneItr == m_mapScenes.end())
        {
            OTTERUS_ERROR("Failed to delete scene object - [{}] does not exist.", sceneName);
            return false;
        }

        const bool wasCurrent = (m_CurrentScene == sceneName);
        if (wasCurrent)
        {
            m_CurrentScene.clear();
            NotifySceneChanged(nullptr);
        }

        m_mapScenes.erase(sceneItr);
        return true;
    }

    bool SceneManager::RenameScene(const std::string& oldName, const std::string& newName)
    {
        const std::string previousName = oldName;
        if (previousName.empty() || newName.empty())
        {
            OTTERUS_ERROR("Failed to rename scene - old or new name is empty.");
            return false;
        }

        if (previousName == newName)
            return true;

        auto sceneItr = m_mapScenes.find(previousName);
        if (sceneItr == m_mapScenes.end())
        {
            OTTERUS_ERROR("Failed to rename scene object - [{}] does not exist.", previousName);
            return false;
        }

        if (m_mapScenes.contains(newName))
        {
            OTTERUS_ERROR("Failed to rename scene object - [{}] already exists.", newName);
            return false;
        }

        auto scene = sceneItr->second;
        if (!otterus_utils::KeyChange(m_mapScenes, previousName, newName))
        {
            OTTERUS_ERROR("Failed to change key for scene [{}] to [{}].", previousName, newName);
            return false;
        }

        if (scene)
            scene->SetName(newName);

        if (m_CurrentScene == previousName)
            m_CurrentScene = newName;

        return true;
    }

    bool SceneManager::HasScene(const std::string& sceneName) const
    {
        return m_mapScenes.contains(sceneName);
    }

    bool SceneManager::OpenScene(const std::string& sceneFilePath)
    {
        if (sceneFilePath.empty())
            return false;

        if (auto existing = GetSceneByPath(sceneFilePath))
        {
            SetCurrentScene(existing->GetName());
            return true;
        }

        auto& assetDatabase = ASSET_DATABASE();
        auto record = assetDatabase.FindByPath(sceneFilePath);
        if (!record && assetDatabase.IsUnderRoot(sceneFilePath))
            record = assetDatabase.Register(sceneFilePath);

        const std::string baseName = record
            ? record->meta.name
            : fs::path{ sceneFilePath }.stem().string();
        const std::string uniqueName = MakeUniqueSceneName(baseName);

        auto loadedScene = std::make_shared<SceneObject>(uniqueName);
        otterus_core::Loaders::SceneLoader sceneLoader{};
        if (!sceneLoader.LoadScene(loadedScene->GetRegistry(), sceneFilePath, loadedScene->GetSceneData()))
            return false;

        loadedScene->SetFilePath(otterus_filesystem::NormalizePath(sceneFilePath));
        loadedScene->SetUID(record ? record->meta.uid : otterus_utils::INVALID_UID);

        m_mapScenes.emplace(uniqueName, loadedScene);
        SetCurrentScene(uniqueName);
        return true;
    }

    bool SceneManager::OpenSceneByName(const std::string& sceneName)
    {
        if (HasScene(sceneName))
        {
            SetCurrentScene(sceneName);
            return true;
        }

        if (auto record = ASSET_DATABASE().FindByName(otterus_utils::AssetType::SCENE, sceneName))
            return OpenScene(record->path);

        OTTERUS_ERROR("Failed to open scene [{}]: not found in SceneManager or AssetDatabase.", sceneName);
        return false;
    }

    bool SceneManager::SaveCurrentScene()
    {
        auto currentScene = GetCurrentScene();
        if (!currentScene || !currentScene->HasFilePath())
            return false;

        return SaveSceneToFile(currentScene->GetName(), currentScene->GetFilePath());
    }

    bool SceneManager::SaveSceneAs(const std::string& sceneFilePath)
    {
        auto currentScene = GetCurrentScene();
        if (!currentScene || sceneFilePath.empty())
            return false;

        fs::path targetPath{ sceneFilePath };
        if (targetPath.extension().empty())
            targetPath.replace_extension(otterus_utils::SCENE_EXTENSION);

        return SaveSceneToFile(currentScene->GetName(), targetPath.generic_string());
    }

    bool SceneManager::SaveSceneToFile(const std::string& sceneName, const std::string& sceneFilePath)
    {
        auto scene = GetScene(sceneName);
        if (!scene || sceneFilePath.empty())
            return false;

        otterus_core::Loaders::SceneLoader sceneLoader{};
        if (!sceneLoader.SaveScene(scene->GetRegistry(), sceneFilePath, scene->GetSceneData()))
            return false;

        const std::string normPath = otterus_filesystem::NormalizePath(sceneFilePath);
        scene->SetFilePath(normPath);

        auto& assetDatabase = ASSET_DATABASE();
        std::string targetName = fs::path{ normPath }.stem().string();
        if (assetDatabase.IsUnderRoot(normPath))
        {
            auto record = assetDatabase.FindByPath(normPath);
            if (!record)
                record = assetDatabase.Register(normPath);

            if (record)
            {
                scene->SetUID(record->meta.uid);
                targetName = record->meta.name;
            }
        }

        if (targetName != scene->GetName() && !HasScene(targetName))
            RenameScene(scene->GetName(), targetName);

        return true;
    }

    bool SceneManager::ImportTilemap(const std::string& tilemapFilePath)
    {
        auto currentScene = GetCurrentScene();
        if (!currentScene || tilemapFilePath.empty())
            return false;

        if (!fs::exists(tilemapFilePath))
        {
            OTTERUS_ERROR("Failed to import tilemap: file [{}] does not exist.", tilemapFilePath);
            return false;
        }

        auto& registry = currentScene->GetRegistry().GetRegistry();
        auto tiles = registry.view<otterus_core::ECS::TileComponent>();
        registry.destroy(tiles.begin(), tiles.end());

        otterus_core::Loaders::TilemapLoader tilemapLoader{};
        if (!tilemapLoader.LoadTilemap(currentScene->GetRegistry(), tilemapFilePath, true))
        {
            OTTERUS_ERROR("Failed to import tilemap [{}].", tilemapFilePath);
            return false;
        }

        if (!currentScene->HasTileLayers())
            currentScene->AddNewLayer();

        GetCommandManager().Clear();
        GetToolManager().SetSelectedEntity(entt::null);
        return true;
    }

    bool SceneManager::ExportTilemap(const std::string& tilemapFilePath)
    {
        auto currentScene = GetCurrentScene();
        if (!currentScene || tilemapFilePath.empty())
            return false;

        otterus_core::Loaders::TilemapLoader tilemapLoader{};
        return tilemapLoader.SaveTilemap(currentScene->GetRegistry(), tilemapFilePath, true);
    }

    std::shared_ptr<SceneObject> SceneManager::GetScene(const std::string& sceneName)
    {
        auto sceneItr = m_mapScenes.find(sceneName);
        if (sceneItr == m_mapScenes.end())
        {
            OTTERUS_ERROR("Failed to get scene object - [{}] does not exist.", sceneName);
            return nullptr;
        }

        return sceneItr->second;
    }

    std::shared_ptr<SceneObject> SceneManager::GetSceneByUID(otterus_utils::AssetUID sceneUID) const
    {
        if (sceneUID == otterus_utils::INVALID_UID)
            return nullptr;

        for (const auto& [name, scene] : m_mapScenes)
        {
            if (scene && scene->GetUID() == sceneUID)
                return scene;
        }
        return nullptr;
    }

    std::shared_ptr<SceneObject> SceneManager::GetSceneByPath(const std::string& sceneFilePath) const
    {
        const std::string normPath = otterus_filesystem::NormalizePath(sceneFilePath);
        if (normPath.empty())
            return nullptr;

        for (const auto& [name, scene] : m_mapScenes)
        {
            if (scene && otterus_filesystem::NormalizePath(scene->GetFilePath()) == normPath)
                return scene;
        }
        return nullptr;
    }

    std::shared_ptr<SceneObject> SceneManager::GetCurrentScene()
    {
        if (m_CurrentScene.empty())
            return nullptr;

        auto sceneItr = m_mapScenes.find(m_CurrentScene);
        if (sceneItr == m_mapScenes.end())
        {
            OTTERUS_ERROR("Failed to get scene object - [{}] does not exist.", m_CurrentScene);
            return nullptr;
        }

        return sceneItr->second;
    }

    std::vector<std::string> SceneManager::GetSceneNames() const
    {
        return otterus_utils::GetKeys(m_mapScenes);
    }

    ToolManager& SceneManager::GetToolManager()
    {
        if (!m_ToolManager)
            m_ToolManager = std::make_unique<ToolManager>();
        OTTERUS_ASSERT(m_ToolManager && "Tool Manager must be valid.");
        return *m_ToolManager;
    }

    CommandManager& SceneManager::GetCommandManager()
    {
        if (!m_CmdManager)
            m_CmdManager = std::make_unique<CommandManager>();
        OTTERUS_ASSERT(m_CmdManager && "Command Manager must be valid.");
        return *m_CmdManager;
    }

    void SceneManager::SetCurrentTileset(const std::string& tilesetID)
    {
        m_CurrentTileset = tilesetID;

        if (!m_ToolManager)
            return;

        m_ToolManager->SetToolsCurrentTileset(tilesetID);
    }

    void SceneManager::SetCurrentScene(const std::string& sceneName)
    {
        if (sceneName.empty())
        {
            if (!m_CurrentScene.empty())
            {
                m_CurrentScene.clear();
                NotifySceneChanged(nullptr);
            }
            return;
        }

        auto sceneItr = m_mapScenes.find(sceneName);
        if (sceneItr == m_mapScenes.end())
        {
            OTTERUS_ERROR("Failed to set current scene - [{}] does not exist.", sceneName);
            return;
        }

        if (m_CurrentScene == sceneName)
            return;

        m_CurrentScene = sceneName;
        NotifySceneChanged(sceneItr->second);
    }
}
