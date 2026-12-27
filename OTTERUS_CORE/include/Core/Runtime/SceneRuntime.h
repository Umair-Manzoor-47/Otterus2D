#pragma once

#include "Core/Scene/SceneData.h"

#include <glm/glm.hpp>
#include <string>

namespace otterus_core::ECS
{
    class Registry;
}

namespace otterus_rendering
{
    class Framebuffer;
}

namespace otterus_core
{
    class SceneRuntime
    {
    private:
        static constexpr float FIXED_TIMESTEP = 1.0f / 60.0f;
        bool m_IsRunning{ false };

    private:
        void InitializePhysicsEntities( ECS::Registry& runtimeRegistry );

    public:
        SceneRuntime() = default;
        ~SceneRuntime() = default;

        bool Start( ECS::Registry& runtimeRegistry,
                    const SceneData& sceneData,
                    const std::string& entryScript = "./assets/scripts/main.lua" );
        void Stop( ECS::Registry& runtimeRegistry );
        void Update( ECS::Registry& runtimeRegistry );
        void Render( ECS::Registry& runtimeRegistry,
                     otterus_rendering::Framebuffer& targetFb,
                     const glm::vec4& clearColor = glm::vec4{ 0.0f, 0.0f, 0.0f, 1.0f } ) const;

        bool IsRunning() const { return m_IsRunning; }
    };
}
