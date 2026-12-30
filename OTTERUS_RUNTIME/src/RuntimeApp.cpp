#include "RuntimeApp.h"

#include <Core/CoreUtilities/CoreEngineData.h>
#include <Core/ECS/MainRegistry.h>
#include <Core/Loaders/SceneLoader.h>
#include <Core/Resources/AssetDatabase.h>
#include <Core/Resources/AssetManager.h>
#include <Core/Scripting/InputManager.h>
#include <Logger/Logger.h>
#include <Profiler/Profiler.h>
#include <Rendering/Core/Camera2D.h>
#include <Windowing/Inputs/Keyboard.h>
#include <Windowing/Inputs/Mouse.h>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <glad/glad.h>
#include <iostream>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
extern "C" {
    __declspec( dllexport ) DWORD NvOptimusEnablement = 0x00000001;
    __declspec( dllexport ) int AmdPowerXpressRequestHighPerformance = 1;
}
#endif

namespace otterus_runtime
{
    void RuntimeApp::ShowStartupError( const std::string& message ) const
    {
        OTTERUS_ERROR( "{}", message );
        std::cerr << message << "\n";
        SDL_ShowSimpleMessageBox(
            SDL_MESSAGEBOX_ERROR,
            m_Config.title.empty() ? "Otterus2D Runtime Error" : m_Config.title.c_str(),
            message.c_str(),
            m_Window ? m_Window->GetWindow().get() : nullptr );
    }

    bool RuntimeApp::SetWorkingDirectoryToExecutable()
    {
        char* basePath = SDL_GetBasePath();
        if ( !basePath )
            return false;

        std::error_code ec;
        std::filesystem::current_path( std::filesystem::path{ basePath }, ec );
        SDL_free( basePath );

        if ( ec )
        {
            OTTERUS_ERROR( "Failed to set working directory to executable path: {}", ec.message() );
            return false;
        }

        return true;
    }

    bool RuntimeApp::Initialize()
    {
#ifndef NDEBUG
        OTTERUS_INIT_LOGS( true, false );
#else
        OTTERUS_INIT_LOGS( false, false );
#endif

        SetWorkingDirectoryToExecutable();

        if ( !otterus_core::GameConfigSerializer::Load( "game.json", m_Config ) )
        {
            ShowStartupError( "Failed to load game.json next to the executable." );
            return false;
        }

        if ( SDL_Init( SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_TIMER ) != 0 )
        {
            ShowStartupError( std::string{ "Failed to initialize SDL: " } + SDL_GetError() );
            return false;
        }
        m_SdlInitialized = true;

        if ( SDL_GL_LoadLibrary( nullptr ) != 0 )
        {
            OTTERUS_ERROR( "Failed to load OpenGL library: {}", SDL_GetError() );
            return false;
        }

        SDL_GL_SetAttribute( SDL_GL_CONTEXT_MAJOR_VERSION, 4 );
        SDL_GL_SetAttribute( SDL_GL_CONTEXT_MINOR_VERSION, 5 );
        SDL_GL_SetAttribute( SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE );
        SDL_GL_SetAttribute( SDL_GL_RED_SIZE, 8 );
        SDL_GL_SetAttribute( SDL_GL_GREEN_SIZE, 8 );
        SDL_GL_SetAttribute( SDL_GL_BLUE_SIZE, 8 );
        SDL_GL_SetAttribute( SDL_GL_DEPTH_SIZE, 24 );
        SDL_GL_SetAttribute( SDL_GL_STENCIL_SIZE, 8 );
        SDL_GL_SetAttribute( SDL_GL_DOUBLEBUFFER, 1 );
        SDL_GL_SetAttribute( SDL_GL_ACCELERATED_VISUAL, 1 );

        Uint32 windowFlags = SDL_WINDOW_OPENGL;
        if ( m_Config.resizable )
            windowFlags |= SDL_WINDOW_RESIZABLE;
        if ( m_Config.fullscreen )
            windowFlags |= SDL_WINDOW_FULLSCREEN_DESKTOP;

        m_Window = std::make_unique<otterus_windowing::Window>(
            m_Config.title,
            m_Config.windowWidth,
            m_Config.windowHeight,
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            m_Config.vsync,
            windowFlags );

        if ( !m_Window || !m_Window->GetWindow() )
        {
            OTTERUS_ERROR( "Failed to create standalone window." );
            return false;
        }

        m_Window->SetGLContext( SDL_GL_CreateContext( m_Window->GetWindow().get() ) );
        if ( !m_Window->GetGLContext() )
        {
            OTTERUS_ERROR( "Failed to create OpenGL context: {}", SDL_GetError() );
            return false;
        }

        SDL_GL_MakeCurrent( m_Window->GetWindow().get(), m_Window->GetGLContext() );
        SDL_GL_SetSwapInterval( m_Config.vsync ? 1 : 0 );

        if ( gladLoadGLLoader( SDL_GL_GetProcAddress ) == 0 )
        {
            OTTERUS_ERROR( "Failed to initialize GLAD." );
            return false;
        }

        auto& mainRegistry = MAIN_REGISTRY();
        mainRegistry.Initialize();

        if ( !mainRegistry.GetAssetManager().LoadDefaultShaders() )
        {
            OTTERUS_ERROR( "Failed to load embedded default shaders." );
            return false;
        }

        if ( !mainRegistry.GetAssetManager().CreateDefaultFonts() )
        {
            OTTERUS_ERROR( "Failed to load default fonts." );
            return false;
        }

        otterus_core::CoreEngineData::RegisterMetaFunctions();

        auto& assetDatabase = ASSET_DATABASE();
        assetDatabase.Scan( m_Config.assetsRoot );
        assetDatabase.ImportAll( ASSET_MANAGER() );

        otterus_core::Loaders::SceneLoader sceneLoader{};
        if ( !sceneLoader.LoadScene( m_RuntimeRegistry, m_Config.startScene, m_SceneData ) )
        {
            ShowStartupError( "Failed to load start scene [" + m_Config.startScene + "]." );
            return false;
        }

        const int canvasWidth = m_SceneData.canvas.width > 0 ? m_SceneData.canvas.width : m_Config.windowWidth;
        const int canvasHeight = m_SceneData.canvas.height > 0 ? m_SceneData.canvas.height : m_Config.windowHeight;

        m_SceneFBO = std::make_unique<otterus_rendering::Framebuffer>( canvasWidth, canvasHeight, false );

        if ( !m_SceneRuntime.Start( m_RuntimeRegistry, m_SceneData, m_Config.entryScript ) )
        {
            ShowStartupError( "Failed to start scene runtime with entry script [" + m_Config.entryScript + "]." );
            return false;
        }

        m_IsRunning = true;
        return true;
    }

    void RuntimeApp::ProcessEvents()
    {
        OTTERUS_PROFILE_SCOPE();
        auto& inputManager = otterus_core::InputManager::GetInstance();
        auto& keyboard = inputManager.GetKeyboard();
        auto& mouse = inputManager.GetMouse();

        while ( SDL_PollEvent( &m_Event ) )
        {
            switch ( m_Event.type )
            {
            case SDL_QUIT:
                m_IsRunning = false;
                break;
            case SDL_KEYDOWN:
                keyboard.OnKeyPressed( m_Event.key.keysym.sym );
                break;
            case SDL_KEYUP:
                keyboard.OnKeyReleased( m_Event.key.keysym.sym );
                break;
            case SDL_MOUSEBUTTONDOWN:
                mouse.OnBtnPressed( m_Event.button.button );
                break;
            case SDL_MOUSEBUTTONUP:
                mouse.OnBtnReleased( m_Event.button.button );
                break;
            case SDL_MOUSEWHEEL:
                mouse.SetMouseWheelX( m_Event.wheel.x );
                mouse.SetMouseWheelY( m_Event.wheel.y );
                break;
            case SDL_MOUSEMOTION:
                mouse.SetMouseMoving( true );
                break;
            case SDL_WINDOWEVENT:
                if ( m_Event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED )
                {
                    m_Window->SetWidth( m_Event.window.data1 );
                    m_Window->SetHeight( m_Event.window.data2 );
                }
                break;
            default:
                break;
            }
        }
    }

    void RuntimeApp::Update()
    {
        OTTERUS_PROFILE_SCOPE();
        CORE_GLOBALS().UpdateDeltaTime();
        m_SceneRuntime.Update( m_RuntimeRegistry );

        auto& inputManager = otterus_core::InputManager::GetInstance();
        inputManager.GetKeyboard().Update();
        inputManager.GetMouse().Update();
    }

    void RuntimeApp::PresentToWindow() const
    {
        // TODO(standalone): Store letterboxed destination rect and remap InputManager mouse coordinates into canvas space.
        int drawableW = 0;
        int drawableH = 0;
        SDL_GL_GetDrawableSize( m_Window->GetWindow().get(), &drawableW, &drawableH );
        if ( drawableW <= 0 || drawableH <= 0 )
            return;

        const int srcW = m_SceneFBO->GetWidth();
        const int srcH = m_SceneFBO->GetHeight();
        if ( srcW <= 0 || srcH <= 0 )
            return;

        glBindFramebuffer( GL_FRAMEBUFFER, 0 );
        glViewport( 0, 0, drawableW, drawableH );
        glClearColor( 0.0f, 0.0f, 0.0f, 1.0f );
        glClear( GL_COLOR_BUFFER_BIT );

        const float scale = std::min(
            static_cast<float>( drawableW ) / static_cast<float>( srcW ),
            static_cast<float>( drawableH ) / static_cast<float>( srcH ) );
        const int dstW = std::max( 1, static_cast<int>( std::lround( srcW * scale ) ) );
        const int dstH = std::max( 1, static_cast<int>( std::lround( srcH * scale ) ) );
        const int dstX = ( drawableW - dstW ) / 2;
        const int dstY = ( drawableH - dstH ) / 2;

        glBindFramebuffer( GL_READ_FRAMEBUFFER, m_SceneFBO->GetID() );
        glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
        glBlitFramebuffer(
            0, 0, srcW, srcH,
            dstX, dstY, dstX + dstW, dstY + dstH,
            GL_COLOR_BUFFER_BIT,
            GL_NEAREST );
        glBindFramebuffer( GL_FRAMEBUFFER, 0 );
    }

    void RuntimeApp::Render()
    {
        OTTERUS_PROFILE_SCOPE();
        if ( m_RuntimeRegistry.HasContext<std::shared_ptr<otterus_rendering::Camera2D>>() )
        {
            const auto& camera = m_RuntimeRegistry.GetContext<std::shared_ptr<otterus_rendering::Camera2D>>();
            if ( camera->GetWidth() > 0 && camera->GetHeight() > 0 )
                m_SceneFBO->Resize( camera->GetWidth(), camera->GetHeight() );
        }

        m_SceneRuntime.Render( m_RuntimeRegistry, *m_SceneFBO );
        PresentToWindow();
        {
            OTTERUS_PROFILE_SCOPE_N( "SwapWindow" );
            SDL_GL_SwapWindow( m_Window->GetWindow().get() );
        }
    }

    void RuntimeApp::CleanUp()
    {
        if ( m_SceneRuntime.IsRunning() )
            m_SceneRuntime.Stop( m_RuntimeRegistry );

        // Destroy OpenGL framebuffer resources before Window::~Window() deletes the GL context.
        m_SceneFBO.reset();
        m_Window.reset();

        if ( m_SdlInitialized )
        {
            SDL_Quit();
            m_SdlInitialized = false;
        }
    }

    bool RuntimeApp::Run()
    {
        if ( !Initialize() )
        {
            CleanUp();
            return false;
        }

#if !defined( NDEBUG ) || defined( OTTERUS_ENABLE_RUNTIME_PROFILING )
        OTTERUS_PROFILE_STARTUP();
#endif

        while ( m_IsRunning )
        {
            ProcessEvents();
            Update();
            Render();
            OTTERUS_PROFILE_FRAME();
        }

#if !defined( NDEBUG ) || defined( OTTERUS_ENABLE_RUNTIME_PROFILING )
        OTTERUS_PROFILE_SHUTDOWN();
#endif

        CleanUp();
        return true;
    }
}
