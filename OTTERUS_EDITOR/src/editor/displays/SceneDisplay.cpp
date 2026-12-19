#include "SceneDisplay.h"
#include <Rendering/Buffers/Framebuffer.h>
#include <Core/ECS/MainRegistry.h>
#include <Core/Systems/ScriptingSystem.h>
#include <Logger/Logger.h>
#include <Core/Systems/AnimationSystem.h>
#include <Core/Systems/PhysicsSystem.h>
#include <Sounds/MusicPlayer/MusicPlayer.h>
#include <Sounds/SoundPlayer/SoundFxPlayer.h>
#include <Physics/Box2Dwrappers.h>
#include <Core/CoreUtilities/CoreEngineData.h>
#include <Rendering/Core/Camera2D.h>
#include <Core/Resources/AssetManager.h>

#include <algorithm>
#include <ImGui.h>

#include "core/Systems/RenderShapeSystem.h"
#include "Core/Systems/LightingSystem.h"
#include "Core/Systems/RenderSystem.h"
#include "core/Systems/RenderUISystem.h"
#include "Core/ECS/Components/AllComponents.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include "editor/utilities/EditorFrameBuffer.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/ImGuiUtils.h"
#include "physics/ContactListener.h"
#include "Rendering/Core/Renderer.h"

constexpr float one_over_sixty = 1.f / 60.f;
using namespace otterus_rendering;
using namespace otterus_core::Systems;
using namespace otterus_core::ECS;

namespace otterus_editor {

	SceneDisplay::SceneDisplay()
		: m_PlayScene{ false }
        , m_SceneLoaded{ false }
	{}

    void SceneDisplay::LoadScene()
    {
		auto& mainRegistry = MAIN_REGISTRY();
		auto currentScene = SCENE_MANAGER().GetCurrentScene();

		if (!currentScene)
			return;

		currentScene->CopySceneToRuntime();

		auto& runtimeRegistry = currentScene->GetRuntimeRegistry();
	    auto lua = runtimeRegistry.AddToContext<std::shared_ptr<sol::state>>(std::make_shared<sol::state>());

		const auto& canvas = currentScene->GetCanvas();

		runtimeRegistry.AddToContext<std::shared_ptr<Camera2D>>(std::make_shared<Camera2D>(canvas.width, canvas.height));
		runtimeRegistry.AddToContext<std::shared_ptr<SceneLighting>>(std::make_shared<SceneLighting>(currentScene->GetLighting()));

		auto physicsWorld =
			runtimeRegistry.AddToContext<otterus_physics::PhysicsWorld>(std::make_shared<b2World>( b2Vec2{0.f, CORE_GLOBALS().GetGravity()} ));

		auto contactListener =
			runtimeRegistry.AddToContext<std::shared_ptr<otterus_physics::ContactListener>>(std::make_shared<otterus_physics::ContactListener>());

		physicsWorld->SetContactListener(contactListener.get());

		// Systems
		auto scriptingSystem =
			mainRegistry.GetContext<std::shared_ptr<ScriptingSystem>>();

		if (!lua)
			lua = std::make_shared<sol::state>();

	    lua->open_libraries(
	        sol::lib::base,
	        sol::lib::math,
	        sol::lib::os,
	        sol::lib::table,
	        sol::lib::io,
	        sol::lib::string,
	        sol::lib::package
	    );

	    ScriptingSystem::RegisterLuaBindings(*lua, runtimeRegistry);
	    ScriptingSystem::RegisterLuaFunctions(*lua, runtimeRegistry);

	    // We need to initialize all the physics entities
	    auto physicsEntities = runtimeRegistry.GetRegistry().view<PhysicsComponent>();
	    const auto& coreGlobals = otterus_core::CoreEngineData::GetInstance();

	    for (auto entity : physicsEntities)
	    {
	        Entity ent{ runtimeRegistry, entity };

	        const bool bBoxCollider{ ent.HasComponent<BoxColliderComponent>() };
	        const bool bCircleCollider{ ent.HasComponent<CircleColliderComponent>() };

	        if (!bBoxCollider && !bCircleCollider)
	        {
	            OTTERUS_ERROR("Entity must have a box or circle collider component to initialize physics on it.");
	            continue;
	        }

	        auto& physics = ent.GetComponent<PhysicsComponent>();
	        auto& physicsAttributes = physics.GetChangableAttributes();

	        if (bBoxCollider)
	        {
	            const auto& boxCollider = ent.GetComponent<BoxColliderComponent>();
	            physicsAttributes.boxSize = glm::vec2{ boxCollider.width, boxCollider.height };
	            physicsAttributes.offset = boxCollider.offset;
	        }
	        else if (bCircleCollider)
	        {
	            const auto& circleCollider = ent.GetComponent<CircleColliderComponent>();
	            physicsAttributes.radius = circleCollider.radius;
	            physicsAttributes.offset = circleCollider.offset;
	        }

	        const auto& transform = ent.GetComponent<TransformComponent>();
	        physicsAttributes.position = transform.position;
	        physicsAttributes.scale = transform.scale;
	        physicsAttributes.objectData.entityId = static_cast<std::uint32_t>(entity);

	        /*
	         * TODO: Set Filters/Masks/Group Index
	         */

	        physics.Init(physicsWorld, coreGlobals.WindowWidth(), coreGlobals.WindowHeight());
	    }

	    if (!scriptingSystem->LoadMainScript(*lua, runtimeRegistry)) {
	        OTTERUS_ERROR("Failed to load the main lua script.");
	        return;
	    }
		m_ActivePlayScene = currentScene;
		m_SceneLoaded = true;
		m_PlayScene = true;
    }

	void SceneDisplay::UnloadScene()
	{
		if (m_ActivePlayScene)
		{
			auto& runtimeRegistry = m_ActivePlayScene->GetRuntimeRegistry();
			runtimeRegistry.ClearRegistry();
			runtimeRegistry.RemoveContext<std::shared_ptr<Camera2D>>();
			runtimeRegistry.RemoveContext<std::shared_ptr<SceneLighting>>();
			runtimeRegistry.RemoveContext<std::shared_ptr<sol::state>>();
			runtimeRegistry.RemoveContext<otterus_physics::PhysicsWorld>();
			runtimeRegistry.RemoveContext<std::shared_ptr<otterus_physics::ContactListener>>();
		}
		m_ActivePlayScene.reset();
		m_SceneLoaded = false;
		m_PlayScene = false;

		auto& mainRegistry = MAIN_REGISTRY();
		mainRegistry.GetMusicPlayer().Stop();
		mainRegistry.GetSoundPlayer().Stop(-1);
	}

	void SceneDisplay::OnSceneChanged(const std::shared_ptr<SceneObject>& newScene)
	{
		if (m_SceneLoaded)
			UnloadScene();
	}

	void SceneDisplay::DrawToolbar() {
		auto& mainRegistry = MAIN_REGISTRY();
		auto& assetManager = mainRegistry.GetAssetManager();

		auto playTexture = assetManager.GetEditorTexture( "play_button" );
		auto stopTexture = assetManager.GetEditorTexture( "stop_button" );
		OTTERUS_ASSERT(playTexture && stopTexture);


		const auto& tokens = THEME_TOKENS();
		const auto& metrics = THEME_METRICS();

		ImGui::Separator();
		ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {0.f, 0.f});
		if ( ui::ActiveImageButton( "##PlayButton",
									(ImTextureID)playTexture->GetID(),
									ImVec2{
										(float)playTexture->GetWidth() * metrics.toolbarIconScale,
										(float)playTexture->GetHeight() * metrics.toolbarIconScale,
									},
									m_PlayScene,
									tokens.playActiveBg ) &&
			 !m_SceneLoaded )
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
									!m_PlayScene,
									tokens.stopActiveBg ) &&
			 m_SceneLoaded )
		{
			UnloadScene();
		}

		ui::ItemTooltip( "Stop Scene" );
		ImGui::PopStyleVar(1);

		if ( auto currentScene = SCENE_MANAGER().GetCurrentScene() )
		{
			ImGui::SameLine();
			if ( ImGui::Button( "Lighting" ) )
				ImGui::OpenPopup( "SceneLightingPopup" );

			if ( ImGui::BeginPopup( "SceneLightingPopup" ) )
			{
				auto* runtimeLighting = ( m_SceneLoaded && m_PlayScene ) ? currentScene->GetRuntimeLighting() : nullptr;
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
        if (!ImGui::Begin("Scene", &isOpen))
        {
            ImGui::End();
            return;
        }

		DrawToolbar();

		auto& editorFramebuffers = MAIN_REGISTRY().GetContext<std::shared_ptr<EditorFramebuffers>>();
		const auto& fb = editorFramebuffers->mapFramebuffers[ FramebufferType::SCENE ];
		const auto& engineData = otterus_core::CoreEngineData::GetInstance();

		int targetWidth  = engineData.WindowWidth();
		int targetHeight = engineData.WindowHeight();

		if ( auto currentScene = SCENE_MANAGER().GetCurrentScene() )
		{
			if ( m_PlayScene && m_SceneLoaded )
			{
				auto& runtimeRegistry = currentScene->GetRuntimeRegistry();
				if ( runtimeRegistry.HasContext<std::shared_ptr<Camera2D>>() )
				{
					const auto& camera = runtimeRegistry.GetContext<std::shared_ptr<Camera2D>>();
					targetWidth  = camera->GetWidth();
					targetHeight = camera->GetHeight();
				}
			}
			else
			{
				const auto& canvas = currentScene->GetCanvas();
				targetWidth  = canvas.width;
				targetHeight = canvas.height;
			}
		}

		// Sync framebuffer resolution with active camera / canvas before rendering this frame
		if (targetWidth > 0 && targetHeight > 0)
		{
			fb->Resize(targetWidth, targetHeight);
		}

		RenderScene();

        if (ImGui::BeginChild("##SceneChild", ImVec2{ 0.f, 0.f }, false, ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar))
        {
            const int fbWidth  = fb->GetWidth();
            const int fbHeight = fb->GetHeight();

            // Aspect-fit within available ImGui window
            ImVec2 avail = ImGui::GetContentRegionAvail();
            if (avail.x > 0.0f && avail.y > 0.0f && fbWidth > 0 && fbHeight > 0)
            {
                float scale = std::min(avail.x / fbWidth, avail.y / fbHeight);
                ImVec2 renderSize{ fbWidth * scale, fbHeight * scale };

                ImGui::SetCursorPos(ImVec2{ (avail.x - renderSize.x) * 0.5f, (avail.y - renderSize.y) * 0.5f });

                ImGui::Image(
                    (ImTextureID)fb->GetTextureID(),
                    renderSize,
                    ImVec2{ 0.f, 1.f },
                    ImVec2{ 1.f, 0.f }
                );
            }
        }
        ImGui::EndChild();

        ImGui::End();
    }

    void SceneDisplay::RenderScene() const {
		auto& mainRegistry = MAIN_REGISTRY();
		auto& editorFramebuffers = mainRegistry.GetContext<std::shared_ptr<EditorFramebuffers>>();
		auto& renderer = mainRegistry.GetContext<std::shared_ptr<Renderer>>();

		auto& lightingSystem = mainRegistry.GetContext<std::shared_ptr<LightingSystem>>();
		auto& renderSystem = mainRegistry.GetContext<std::shared_ptr<RenderSystem>>();
		auto& renderUISystem = mainRegistry.GetContext<std::shared_ptr<RenderUISystem>>();
		auto& renderShapeSystem = mainRegistry.GetContext<std::shared_ptr<RenderShapeSystem>>();

		const auto& fb = editorFramebuffers->mapFramebuffers[ FramebufferType::SCENE ];

		fb->CheckResize();
		fb->Bind();
		renderer->SetViewport( 0, 0, fb->GetWidth(), fb->GetHeight() );
		const auto& clearColor = THEME_TOKENS().sceneViewportClear;
		renderer->SetClearColor( clearColor.x, clearColor.y, clearColor.z, clearColor.w );
		renderer->ClearBuffers( true, true, false );

		auto currentScene = SCENE_MANAGER().GetCurrentScene();

		if (currentScene && m_PlayScene && m_SceneLoaded)
		{
			auto& runtimeRegistry = currentScene->GetRuntimeRegistry();
			if (runtimeRegistry.HasContext<std::shared_ptr<Camera2D>>())
			{
				auto& camera = runtimeRegistry.GetContext<std::shared_ptr<Camera2D>>();
				const auto* runtimeLighting = currentScene->GetRuntimeLighting();
				const bool lightingEnabled = runtimeLighting ? runtimeLighting->enabled : currentScene->GetLighting().enabled;

				if ( lightingEnabled )
					lightingSystem->BeginScenePass( fb->GetWidth(), fb->GetHeight() );

				renderSystem->Update( runtimeRegistry, *camera );

				if ( lightingEnabled )
					lightingSystem->Update( *fb, runtimeRegistry, *camera );

				renderShapeSystem->Update(runtimeRegistry, *camera);
				renderUISystem->Update( runtimeRegistry );
			}
		}

		fb->Unbind();
    }


    void SceneDisplay::Update()
    {
		if (!m_PlayScene) return;
		auto& mainRegistry = MAIN_REGISTRY();
		auto currentScene = SCENE_MANAGER().GetCurrentScene();

		if (!currentScene)
			return;

		auto& runtimeRegistry = currentScene->GetRuntimeRegistry();

		auto& coreGlobals = CORE_GLOBALS();

		auto& camera = runtimeRegistry.GetContext<std::shared_ptr<Camera2D>>();
		if (!camera) {
			OTTERUS_ERROR("Failed to get Camera2D from Registry.");
			return;
		}
		auto& scriptSystem = mainRegistry.GetContext<std::shared_ptr<ScriptingSystem>>();
		scriptSystem->Update(runtimeRegistry);

		camera->Update();

		if (coreGlobals.IsPhysicsEnabled())
		{
			auto& physicsWorld = runtimeRegistry.GetContext<otterus_physics::PhysicsWorld>();
			physicsWorld->Step(	one_over_sixty, coreGlobals.GetVelocityIterations(), coreGlobals.GetPositionIterations() );
			physicsWorld->ClearForces();
		}

		auto& physicsSystem = mainRegistry.GetContext<std::shared_ptr<PhysicsSystem>>();
		physicsSystem->Update(runtimeRegistry);

		auto& animationSystem = mainRegistry.GetContext<std::shared_ptr<AnimationSystem>>();
		animationSystem->Update(runtimeRegistry);

        IDisplay::Update();
    }
}
