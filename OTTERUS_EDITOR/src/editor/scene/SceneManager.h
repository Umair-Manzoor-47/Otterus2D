#pragma once
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "OtterusUtilities/AssetUID.h"


#define SCENE_MANAGER() otterus_editor::SceneManager::GetInstance()
#define COMMAND_MANAGER() SCENE_MANAGER().GetCommandManager()
#define TOOL_MANAGER() SCENE_MANAGER().GetToolManager()

namespace otterus_editor
{
    class SceneObject;
    class ToolManager;
    class CommandManager;

    class SceneManager
    {
    private:
        std::map<std::string, std::shared_ptr<SceneObject>> m_mapScenes;
        std::string m_CurrentScene{ "" }, m_CurrentTileset{ "" };

        std::unique_ptr<ToolManager> m_ToolManager{ nullptr };
        std::unique_ptr<CommandManager> m_CmdManager{ nullptr };
        bool m_IsPlaying{ false };

    private:
        SceneManager() = default;
        ~SceneManager() = default;
        SceneManager(const SceneManager&) = delete;
        SceneManager& operator=(const SceneManager&) = delete;

        std::string MakeUniqueSceneName(const std::string& baseName) const;
        void NotifySceneChanged(const std::shared_ptr<SceneObject>& newScene);

    public:
        static SceneManager& GetInstance();

        bool AddScene(const std::string& sceneName);
        std::shared_ptr<SceneObject> NewScene(const std::string& baseName = "Untitled");
        bool DeleteScene(const std::string& sceneName);
        bool RenameScene(const std::string& oldName, const std::string& newName);
        bool HasScene(const std::string& sceneName) const;

        bool OpenScene(const std::string& sceneFilePath);
        bool OpenSceneByName(const std::string& sceneName);
        bool SaveCurrentScene();
        bool SaveSceneAs(const std::string& sceneFilePath);
        bool SaveSceneToFile(const std::string& sceneName, const std::string& sceneFilePath);

        bool ImportTilemap(const std::string& tilemapFilePath);
        bool ExportTilemap(const std::string& tilemapFilePath);

        std::shared_ptr<SceneObject> GetScene(const std::string& sceneName);
        std::shared_ptr<SceneObject> GetSceneByUID(otterus_utils::AssetUID sceneUID) const;
        std::shared_ptr<SceneObject> GetSceneByPath(const std::string& sceneFilePath) const;
        std::shared_ptr<SceneObject> GetCurrentScene();
        std::vector<std::string> GetSceneNames() const;
        ToolManager& GetToolManager();
        CommandManager& GetCommandManager();

        void SetCurrentTileset(const std::string& tilesetID);
        void SetCurrentScene(const std::string& sceneName);
        inline const std::string& GetCurrentSceneName() const { return m_CurrentScene; }
        inline const std::string& GetCurrentTileset() const { return m_CurrentTileset; }
        inline bool IsScenePlaying() const { return m_IsPlaying; }
        inline void SetScenePlaying(bool playing) { m_IsPlaying = playing; }
    };
}
