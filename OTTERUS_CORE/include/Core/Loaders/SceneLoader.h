#pragma once
#include <string>

namespace otterus_core::ECS
{
    class Registry;
}

namespace otterus_core::Loaders
{
    class SceneLoader
    {
    private:
        bool SaveSceneJSON( ECS::Registry& registry, const std::string& sceneFilePath );
        bool LoadSceneJSON( ECS::Registry& registry, const std::string& sceneFilePath );

        // TODO: Save and load functions for lua serializer

    public:
        SceneLoader() = default;
        ~SceneLoader() = default;

        bool SaveScene( ECS::Registry& registry, const std::string& sceneFilePath, bool useJSON = false );
        bool LoadScene( ECS::Registry& registry, const std::string& sceneFilePath, bool useJSON = false );
    };
}