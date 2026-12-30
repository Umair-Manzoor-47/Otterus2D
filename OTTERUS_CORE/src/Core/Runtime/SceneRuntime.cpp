#include "Core/Runtime/SceneRuntime.h"

#include "Core/CoreUtilities/CoreEngineData.h"
#include "Core/ECS/Components/AllComponents.h"
#include "Core/ECS/Entity.h"
#include "Core/ECS/MainRegistry.h"
#include "Core/ECS/Registry.h"
#include "Core/Systems/AnimationSystem.h"
#include "Core/Systems/LightingSystem.h"
#include "Core/Systems/PhysicsSystem.h"
#include "Core/Systems/RenderShapeSystem.h"
#include "Core/Systems/RenderSystem.h"
#include "Core/Systems/RenderUISystem.h"
#include "Core/Systems/ScriptingSystem.h"

#include <Logger/Logger.h>
#include <Profiler/Profiler.h>
#include <Physics/Box2Dwrappers.h>
#include <Physics/ContactListener.h>
#include <Rendering/Buffers/Framebuffer.h>
#include <Rendering/Core/Camera2D.h>
#include <Rendering/Core/Renderer.h>
#include <Sounds/MusicPlayer/MusicPlayer.h>
#include <Sounds/SoundPlayer/SoundFxPlayer.h>
#include <algorithm>
#include <sol/sol.hpp>

using namespace otterus_core::ECS;
using namespace otterus_core::Systems;
using namespace otterus_rendering;

namespace otterus_core
{
    void SceneRuntime::InitializePhysicsEntities( Registry& runtimeRegistry )
    {
        auto physicsWorld = runtimeRegistry.GetContext<otterus_physics::PhysicsWorld>();
        auto physicsEntities = runtimeRegistry.GetRegistry().view<PhysicsComponent>();
        const auto& coreGlobals = CORE_GLOBALS();

        for ( auto entity : physicsEntities )
        {
            Entity ent{ runtimeRegistry, entity };

            const bool hasBoxCollider = ent.HasComponent<BoxColliderComponent>();
            const bool hasCircleCollider = ent.HasComponent<CircleColliderComponent>();

            if ( !hasBoxCollider && !hasCircleCollider )
            {
                OTTERUS_ERROR( "Entity must have a box or circle collider component to initialize physics on it." );
                continue;
            }

            auto& physics = ent.GetComponent<PhysicsComponent>();
            auto& physicsAttributes = physics.GetChangableAttributes();

            if ( hasBoxCollider )
            {
                const auto& boxCollider = ent.GetComponent<BoxColliderComponent>();
                physicsAttributes.boxSize = glm::vec2{ boxCollider.width, boxCollider.height };
                physicsAttributes.offset = boxCollider.offset;
            }
            else if ( hasCircleCollider )
            {
                const auto& circleCollider = ent.GetComponent<CircleColliderComponent>();
                physicsAttributes.radius = circleCollider.radius;
                physicsAttributes.offset = circleCollider.offset;
            }

            const auto& transform = ent.GetComponent<TransformComponent>();
            physicsAttributes.position = transform.position;
            physicsAttributes.scale = transform.scale;
            physicsAttributes.objectData.entityId = static_cast<std::uint32_t>( entity );

            physics.Init( physicsWorld, coreGlobals.WindowWidth(), coreGlobals.WindowHeight() );
        }
    }

    bool SceneRuntime::Start( Registry& runtimeRegistry,
                              const SceneData& sceneData,
                              const std::string& entryScript )
    {
        if ( m_IsRunning )
            Stop( runtimeRegistry );

        auto& mainRegistry = MAIN_REGISTRY();
        auto& coreGlobals = CORE_GLOBALS();

        const int canvasWidth = sceneData.canvas.width > 0 ? sceneData.canvas.width : coreGlobals.WindowWidth();
        const int canvasHeight = sceneData.canvas.height > 0 ? sceneData.canvas.height : coreGlobals.WindowHeight();
        coreGlobals.SetWindowWidth( std::max( 1, canvasWidth ) );
        coreGlobals.SetWindowHeight( std::max( 1, canvasHeight ) );

        auto lua = runtimeRegistry.AddToContext<std::shared_ptr<sol::state>>( std::make_shared<sol::state>() );
        runtimeRegistry.AddToContext<std::shared_ptr<Camera2D>>(
            std::make_shared<Camera2D>( coreGlobals.WindowWidth(), coreGlobals.WindowHeight() ) );
        runtimeRegistry.AddToContext<std::shared_ptr<SceneLighting>>(
            std::make_shared<SceneLighting>( sceneData.lighting ) );

        auto physicsWorld = runtimeRegistry.AddToContext<otterus_physics::PhysicsWorld>(
            std::make_shared<b2World>( b2Vec2{ 0.f, CORE_GLOBALS().GetGravity() } ) );
        auto contactListener = runtimeRegistry.AddToContext<std::shared_ptr<otterus_physics::ContactListener>>(
            std::make_shared<otterus_physics::ContactListener>() );
        physicsWorld->SetContactListener( contactListener.get() );

        lua->open_libraries(
            sol::lib::base,
            sol::lib::math,
            sol::lib::os,
            sol::lib::table,
            sol::lib::io,
            sol::lib::string,
            sol::lib::package );

        ScriptingSystem::RegisterLuaBindings( *lua, runtimeRegistry );
        ScriptingSystem::RegisterLuaFunctions( *lua, runtimeRegistry );

        InitializePhysicsEntities( runtimeRegistry );

        auto scriptingSystem = mainRegistry.GetContext<std::shared_ptr<ScriptingSystem>>();
        if ( !scriptingSystem->LoadMainScript( *lua, runtimeRegistry, entryScript ) )
        {
            OTTERUS_ERROR( "Failed to load entry script [{}].", entryScript );
            Stop( runtimeRegistry );
            return false;
        }

        m_IsRunning = true;
        return true;
    }

    void SceneRuntime::Stop( Registry& runtimeRegistry )
    {
        runtimeRegistry.ClearRegistry();
        runtimeRegistry.RemoveContext<std::shared_ptr<Camera2D>>();
        runtimeRegistry.RemoveContext<std::shared_ptr<SceneLighting>>();
        runtimeRegistry.RemoveContext<std::shared_ptr<sol::state>>();
        runtimeRegistry.RemoveContext<otterus_physics::PhysicsWorld>();
        runtimeRegistry.RemoveContext<std::shared_ptr<otterus_physics::ContactListener>>();

        m_IsRunning = false;

        auto& mainRegistry = MAIN_REGISTRY();
        if ( mainRegistry.HasContext<std::shared_ptr<ScriptingSystem>>() )
            mainRegistry.GetContext<std::shared_ptr<ScriptingSystem>>()->Reset();

        mainRegistry.GetMusicPlayer().Stop();
        mainRegistry.GetSoundPlayer().Stop( -1 );
    }

    void SceneRuntime::Update( Registry& runtimeRegistry )
    {
        if ( !m_IsRunning )
            return;

        OTTERUS_PROFILE_SCOPE();

        auto& mainRegistry = MAIN_REGISTRY();
        auto& coreGlobals = CORE_GLOBALS();

        if ( !runtimeRegistry.HasContext<std::shared_ptr<Camera2D>>() )
        {
            OTTERUS_ERROR( "Failed to get Camera2D from runtime registry." );
            return;
        }

        auto& camera = runtimeRegistry.GetContext<std::shared_ptr<Camera2D>>();
        auto& scriptSystem = mainRegistry.GetContext<std::shared_ptr<ScriptingSystem>>();
        scriptSystem->Update( runtimeRegistry );

        camera->Update();

        if ( coreGlobals.IsPhysicsEnabled() )
        {
            auto& physicsWorld = runtimeRegistry.GetContext<otterus_physics::PhysicsWorld>();
            physicsWorld->Step(
                FIXED_TIMESTEP,
                coreGlobals.GetVelocityIterations(),
                coreGlobals.GetPositionIterations() );
            physicsWorld->ClearForces();
        }

        mainRegistry.GetContext<std::shared_ptr<PhysicsSystem>>()->Update( runtimeRegistry );
        mainRegistry.GetContext<std::shared_ptr<AnimationSystem>>()->Update( runtimeRegistry );
    }

    void SceneRuntime::Render( Registry& runtimeRegistry,
                               Framebuffer& targetFb,
                               const glm::vec4& clearColor ) const
    {
        OTTERUS_PROFILE_SCOPE();
        auto& mainRegistry = MAIN_REGISTRY();
        auto& renderer = mainRegistry.GetContext<std::shared_ptr<Renderer>>();
        auto& lightingSystem = mainRegistry.GetContext<std::shared_ptr<LightingSystem>>();
        auto& renderSystem = mainRegistry.GetContext<std::shared_ptr<RenderSystem>>();
        auto& renderUISystem = mainRegistry.GetContext<std::shared_ptr<RenderUISystem>>();
        auto& renderShapeSystem = mainRegistry.GetContext<std::shared_ptr<RenderShapeSystem>>();

        targetFb.CheckResize();
        targetFb.Bind();
        renderer->SetViewport( 0, 0, targetFb.GetWidth(), targetFb.GetHeight() );
        renderer->SetClearColor( clearColor.x, clearColor.y, clearColor.z, clearColor.w );
        renderer->ClearBuffers( true, true, false );

        if ( m_IsRunning && runtimeRegistry.HasContext<std::shared_ptr<Camera2D>>() )
        {
            auto& camera = runtimeRegistry.GetContext<std::shared_ptr<Camera2D>>();
            const bool lightingEnabled =
                runtimeRegistry.HasContext<std::shared_ptr<SceneLighting>>() &&
                runtimeRegistry.GetContext<std::shared_ptr<SceneLighting>>()->enabled;

            if ( lightingEnabled )
                lightingSystem->BeginScenePass( targetFb.GetWidth(), targetFb.GetHeight() );

            renderSystem->Update( runtimeRegistry, *camera );

            if ( lightingEnabled )
                lightingSystem->Update( targetFb, runtimeRegistry, *camera );

            renderShapeSystem->Update( runtimeRegistry, *camera );
            renderUISystem->Update( runtimeRegistry );
        }

        targetFb.Unbind();
    }
}
