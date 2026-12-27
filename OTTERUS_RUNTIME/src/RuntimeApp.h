#pragma once

#include <Core/ECS/Registry.h>
#include <Core/Runtime/GameConfig.h>
#include <Core/Runtime/SceneRuntime.h>
#include <Core/Scene/SceneData.h>
#include <Rendering/Buffers/Framebuffer.h>
#include <Windowing/window/window.h>

#include <SDL.h>
#include <memory>

namespace otterus_runtime
{
    class RuntimeApp
    {
    private:
        std::unique_ptr<otterus_windowing::Window> m_Window{ nullptr };
        std::unique_ptr<otterus_rendering::Framebuffer> m_SceneFBO{ nullptr };
        otterus_core::GameConfig m_Config{};
        otterus_core::SceneData m_SceneData{};
        otterus_core::ECS::Registry m_RuntimeRegistry{};
        otterus_core::SceneRuntime m_SceneRuntime{};
        SDL_Event m_Event{};
        bool m_SdlInitialized{ false };
        bool m_IsRunning{ false };

    private:
        void ShowStartupError( const std::string& message ) const;
        bool SetWorkingDirectoryToExecutable();
        bool Initialize();
        void ProcessEvents();
        void Update();
        void Render();
        void PresentToWindow() const;
        void CleanUp();

    public:
        RuntimeApp() = default;
        ~RuntimeApp() = default;

        bool Run();
    };
}
