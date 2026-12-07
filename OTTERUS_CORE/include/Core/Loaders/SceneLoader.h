#pragma once
#include <string>
#include "Core/Scene/SceneData.h"

namespace otterus_core::ECS
{
    class Registry;
}

namespace otterus_core::Loaders
{
    class SceneLoader
    {
    public:
        SceneLoader() = default;
        ~SceneLoader() = default;

        bool SaveScene( ECS::Registry& registry, const std::string& sceneFilePath, const SceneData& sceneData );
        bool LoadScene( ECS::Registry& registry, const std::string& sceneFilePath, SceneData& outSceneData );
    };
}
