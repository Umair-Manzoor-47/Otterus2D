#include "SceneDisplay.h"

#include <Core/CoreUtilities/CoreEngineData.h>
#include <Core/ECS/MainRegistry.h>
#include <Core/Resources/AssetManager.h>
#include <Logger/Logger.h>
#include <Rendering/Buffers/Framebuffer.h>
#include <Rendering/Core/Camera2D.h>
#include <Rendering/Core/Renderer.h>

#include <algorithm>
#include <glm/glm.hpp>
#include <imgui.h>

#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include "editor/utilities/EditorFrameBuffer.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/ImGuiUtils.h"

using namespace otterus_rendering;

namespace otterus_editor
{
    void SceneDisplay::LoadScene()
    {
        auto currentScene = SCENE_MANAGER().GetCurrentScene();
        if ( !currentScene )
            return;

        currentScene->CopySceneToRuntime();

        if ( !m_SceneRuntime.Start( currentScene->GetRuntimeRegistry(), currentScene->GetSceneData() ) )
        {
            OTTERUS_ERROR( "Failed to start play mode for scene [{}].", currentScene->GetName() );
            SCENE_MANAGER().SetScenePlaying( false );
            return;
        }

        m_ActivePlayScene = currentScene;
        SCENE_MANAGER().SetScenePlaying( true );
    }

    void SceneDisplay::UnloadScene()
    {
        if ( m_ActivePlayScene )
            m_SceneRuntime.Stop( m_ActivePlayScene->GetRuntimeRegistry() );

        m_ActivePlayScene.reset();
        SCENE_MANAGER().SetScenePlaying( false );
    }

    void SceneDisplay::OnSceneChanged( const std::shared_ptr<SceneObject>& newScene )
    {
        (void)newScene;
        if ( m_SceneRuntime.IsRunning() )
            UnloadScene();
    }

    void SceneDisplay::DrawToolbar()
    {
        auto& assetManager = MAIN_REGISTRY().GetAssetManager();
        auto playTexture = assetManager.GetEditorTexture( "play_button" );
        auto stopTexture = assetManager.GetEditorTexture( "stop_button" );
        OTTERUS_ASSERT( playTexture && stopTexture );

        const auto& tokens = THEME_TOKENS();
        const auto& metrics = THEME_METRICS();
        const bool isPlaying = m_SceneRuntime.IsRunning();

        ImGui::Separator();
        ImGui::PushStyleVar( ImGuiStyleVar_FramePadding, { 0.f, 0.f } );
        if ( ui::ActiveImageButton( "##PlayButton",
                                    (ImTextureID)playTexture->GetID(),
                                    ImVec2{
                                        (float)playTexture->GetWidth() * metrics.toolbarIconScale,
                                        (float)playTexture->GetHeight() * metrics.toolbarIconScale,
                                    },
                                    isPlaying,
                                    tokens.playActiveBg ) &&
             !isPlaying )
        {
            LoadScene();
        }

        ui::ItemTooltip( "Play Scene" );

        ImGui::SameLine();

        if ( ui::ActiveImageButton( "##StopButton",
                                    (ImTextureID)stopTexture->GetID(),
                                    ImVec2{
                                        (float)stopTexture->GetWidth() * metrics.toolbarIconScale,
                                        (float)stopTexture->GetHeight() * metrics.toolbarIconScale,
                                    },
                                    !isPlaying,
                                    tokens.stopActiveBg ) &&
             isPlaying )
        {
            UnloadScene();
        }

        ui::ItemTooltip( "Stop Scene" );
        ImGui::PopStyleVar( 1 );

        if ( auto currentScene = SCENE_MANAGER().GetCurrentScene() )
        {
            ImGui::SameLine();
            if ( ImGui::Button( "Lighting" ) )
                ImGui::OpenPopup( "SceneLightingPopup" );

            if ( ImGui::BeginPopup( "SceneLightingPopup" ) )
            {
                auto* runtimeLighting = isPlaying ? currentScene->GetRuntimeLighting() : nullptr;
                auto& lighting = runtimeLighting ? *runtimeLighting : currentScene->GetLighting();

                otterus_editor::ui::ToggleSwitch( "Enable Lighting", &lighting.enabled );
                otterus_editor::ui::ColorEdit4U8( "Ambient Color",
                    lighting.ambientColor.r,
                    lighting.ambientColor.g,
                    lighting.ambientColor.b,
                    lighting.ambientColor.a );
                ImGui::EndPopup();
            }
        }
        ImGui::Separator();
    }

    void SceneDisplay::Draw()
    {
        static bool isOpen{ true };
        if ( !ImGui::Begin( "Scene", &isOpen ) )
        {
            ImGui::End();
            return;
        }

        DrawToolbar();

        auto& editorFramebuffers = MAIN_REGISTRY().GetContext<std::shared_ptr<EditorFramebuffers>>();
        const auto& fb = editorFramebuffers->mapFramebuffers[ FramebufferType::SCENE ];
        const auto& engineData = otterus_core::CoreEngineData::GetInstance();

        int targetWidth = engineData.WindowWidth();
        int targetHeight = engineData.WindowHeight();

        if ( auto currentScene = SCENE_MANAGER().GetCurrentScene() )
        {
            if ( m_SceneRuntime.IsRunning() )
            {
                auto& runtimeRegistry = currentScene->GetRuntimeRegistry();
                if ( runtimeRegistry.HasContext<std::shared_ptr<Camera2D>>() )
                {
                    const auto& camera = runtimeRegistry.GetContext<std::shared_ptr<Camera2D>>();
                    targetWidth = camera->GetWidth();
                    targetHeight = camera->GetHeight();
                }
            }
            else
            {
                const auto& canvas = currentScene->GetCanvas();
                targetWidth = canvas.width;
                targetHeight = canvas.height;
            }
        }

        if ( targetWidth > 0 && targetHeight > 0 )
        {
            fb->Resize( targetWidth, targetHeight );
        }

        RenderScene();

        if ( ImGui::BeginChild( "##SceneChild", ImVec2{ 0.f, 0.f }, false, ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar ) )
        {
            const int fbWidth = fb->GetWidth();
            const int fbHeight = fb->GetHeight();

            ImVec2 avail = ImGui::GetContentRegionAvail();
            if ( avail.x > 0.0f && avail.y > 0.0f && fbWidth > 0 && fbHeight > 0 )
            {
                float scale = std::min( avail.x / fbWidth, avail.y / fbHeight );
                ImVec2 renderSize{ fbWidth * scale, fbHeight * scale };

                ImGui::SetCursorPos( ImVec2{ ( avail.x - renderSize.x ) * 0.5f, ( avail.y - renderSize.y ) * 0.5f } );

                ImGui::Image(
                    (ImTextureID)fb->GetTextureID(),
                    renderSize,
                    ImVec2{ 0.f, 1.f },
                    ImVec2{ 1.f, 0.f } );
            }
        }
        ImGui::EndChild();

        ImGui::End();
    }

    void SceneDisplay::RenderScene() const
    {
        auto& mainRegistry = MAIN_REGISTRY();
        auto& editorFramebuffers = mainRegistry.GetContext<std::shared_ptr<EditorFramebuffers>>();
        const auto& fb = editorFramebuffers->mapFramebuffers[ FramebufferType::SCENE ];
        const auto& c = THEME_TOKENS().sceneViewportClear;
        const glm::vec4 clearColor{ c.x, c.y, c.z, c.w };

        if ( auto currentScene = SCENE_MANAGER().GetCurrentScene(); currentScene && m_SceneRuntime.IsRunning() )
        {
            m_SceneRuntime.Render( currentScene->GetRuntimeRegistry(), *fb, clearColor );
            return;
        }

        auto& renderer = mainRegistry.GetContext<std::shared_ptr<Renderer>>();
        fb->CheckResize();
        fb->Bind();
        renderer->SetViewport( 0, 0, fb->GetWidth(), fb->GetHeight() );
        renderer->SetClearColor( clearColor.x, clearColor.y, clearColor.z, clearColor.w );
        renderer->ClearBuffers( true, true, false );
        fb->Unbind();
    }

    void SceneDisplay::Update()
    {
        if ( !m_SceneRuntime.IsRunning() )
            return;

        auto currentScene = SCENE_MANAGER().GetCurrentScene();
        if ( !currentScene )
            return;

        m_SceneRuntime.Update( currentScene->GetRuntimeRegistry() );
        IDisplay::Update();
    }
}
