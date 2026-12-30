#include "MenuDisplay.h"
#include "Logger/Logger.h"
#include "Core/CoreUtilities/CoreEngineData.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include <algorithm>
#include <imgui.h>
#include "OtterusFileSystem/Dialogs/FileDialog.h"
#include "editor/utilities/ImGuiUtils.h"
#include "editor/utilities/ProfilerLauncher.h"
#include "editor/utilities/Fonts/IconsFontAwesome5.h"

namespace otterus_editor
{
    namespace
    {
        template <typename DrawControlFn>
        void DrawMenuControlRow( const char* label, float labelColWidth, float fieldWidth,
                                 const char* tooltip, DrawControlFn&& drawControl )
        {
            ImGui::AlignTextToFramePadding();
            ImGui::TextUnformatted( label );
            ImGui::SameLine( labelColWidth );
            if ( fieldWidth > 0.f )
                ImGui::SetNextItemWidth( fieldWidth );
            drawControl();
            ui::ItemTooltip( tooltip );
        }
    }
    void MenuDisplay::Draw()
    {
        if (ImGui::BeginMainMenuBar())
        {
            if (ImGui::BeginMenu(ICON_FA_FILE " File"))
            {
                if (ImGui::MenuItem(ICON_FA_FILE_ALT "  New", "Ctrl + N"))
                {
                    SCENE_MANAGER().NewScene();
                }

                if ( ImGui::MenuItem( ICON_FA_FOLDER_OPEN "  Open", "Ctrl + O" ) )
                {
                    otterus_filesystem::FileDialog fd{};
                    auto file = fd.OpenFileDialog( "Open Scene", "./assets/", { "*.otscene" } );

                    if (!file.empty() && !SCENE_MANAGER().OpenScene(file))
                    {
                        OTTERUS_ERROR( "Failed to load Scene [{}].", file );
                    }
                }

                if ( ImGui::MenuItem( ICON_FA_SAVE "  Save", "Ctrl + S" ) )
                {
                    auto currentScene = SCENE_MANAGER().GetCurrentScene();
                    if (currentScene)
                    {
                        if (currentScene->HasFilePath())
                        {
                            if (!SCENE_MANAGER().SaveCurrentScene())
                                OTTERUS_ERROR( "Failed to save Scene." );
                        }
                        else
                        {
                            otterus_filesystem::FileDialog fd{};
                            auto file = fd.SaveFileDialog( "Save Scene", "./assets/", { "*.otscene" } );
                            if (!file.empty() && !SCENE_MANAGER().SaveSceneAs(file))
                                OTTERUS_ERROR( "Failed to save Scene." );
                        }
                    }
                    else
                    {
                        OTTERUS_ERROR( "Failed to save scene. No active scene." );
                    }
                }

                if ( ImGui::MenuItem( ICON_FA_SAVE "  Save As...", "Ctrl + Shift + S" ) )
                {
                    if (SCENE_MANAGER().GetCurrentScene())
                    {
                        otterus_filesystem::FileDialog fd{};
                        auto file = fd.SaveFileDialog( "Save Scene As", "./assets/", { "*.otscene" } );
                        if (!file.empty() && !SCENE_MANAGER().SaveSceneAs(file))
                            OTTERUS_ERROR( "Failed to save Scene." );
                    }
                    else
                    {
                        OTTERUS_ERROR( "Failed to save scene. No active scene." );
                    }
                }

                if ( ImGui::MenuItem( ICON_FA_WINDOW_CLOSE "  Exit") )
                {
                    OTTERUS_LOG( "SHOULD EVENTUALLY EXIT!" );
                }

                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( ICON_FA_EDIT " Edit" ) )
            {
                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( ICON_FA_TOOLS " Tools" ) )
            {
#ifdef OTTERUS_ENABLE_PROFILING
                const bool canProfile = SCENE_MANAGER().IsScenePlaying();
                if ( ImGui::MenuItem( ICON_FA_TACHOMETER_ALT "  Profiler", nullptr, false, canProfile ) )
                {
                    LaunchTracyProfiler();
                }
                if ( !canProfile )
                    ui::ItemTooltip( "Play a scene to open the Tracy Profiler", true );
#else
                ImGui::MenuItem( ICON_FA_TACHOMETER_ALT "  Profiler", nullptr, false, false );
                ui::ItemTooltip( "Profiling is disabled in this build", true );
#endif
                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( ICON_FA_VIDEO " Scene" ) )
            {
                if ( auto currentScene = SCENE_MANAGER().GetCurrentScene() )
                {
                    if ( ImGui::TreeNode( "Canvas" ) )
                    {
                        auto& canvas = currentScene->GetCanvas();
                        constexpr float kLabelWidth = 110.f;
                        constexpr float kFieldWidth = 140.f;

                        DrawMenuControlRow( "Width", kLabelWidth, kFieldWidth,
                            "Canvas Width - Clamped minimum = 640", [&]() {
                            if ( ImGui::InputInt( "##_width", &canvas.width, canvas.tileWidth, canvas.tileWidth ) )
                                canvas.width = std::max( 640, canvas.width );
                        } );

                        DrawMenuControlRow( "Height", kLabelWidth, kFieldWidth,
                            "Canvas Height - Clamped minimum = 320", [&]() {
                            if ( ImGui::InputInt( "##_height", &canvas.height, canvas.tileHeight, canvas.tileHeight ) )
                                canvas.height = std::max( 320, canvas.height );
                        } );

                        DrawMenuControlRow( "Tile Width", kLabelWidth, kFieldWidth,
                            "Tile Width - Range [8 : 128]", [&]() {
                            if ( ImGui::InputInt( "##tile_width", &canvas.tileWidth, 8, 8 ) )
                                canvas.tileWidth = std::clamp( canvas.tileWidth, 8, 128 );
                        } );

                        DrawMenuControlRow( "Tile Height", kLabelWidth, kFieldWidth,
                            "Tile Height - Range [8 : 128]", [&]() {
                            if ( ImGui::InputInt( "##tile_height", &canvas.tileHeight, 8, 8 ) )
                                canvas.tileHeight = std::clamp( canvas.tileHeight, 8, 128 );
                        } );

                        ImGui::TreePop();
                    }

                    ImGui::Separator();

                    if ( ImGui::MenuItem( ICON_FA_FOLDER_OPEN "  Import Tilemap" ) )
                    {
                        otterus_filesystem::FileDialog fd{};
                        auto file = fd.OpenFileDialog( "Import Tilemap", "./assets/", { "*.json" } );
                        if ( !file.empty() && !SCENE_MANAGER().ImportTilemap( file ) )
                        {
                            OTTERUS_ERROR( "Failed to import Tilemap [{}].", file );
                        }
                    }

                    if ( ImGui::MenuItem( ICON_FA_SAVE "  Export Tilemap" ) )
                    {
                        otterus_filesystem::FileDialog fd{};
                        auto file = fd.SaveFileDialog( "Export Tilemap", "./assets/", { "*.json" } );
                        if ( !file.empty() && !SCENE_MANAGER().ExportTilemap( file ) )
                        {
                            OTTERUS_ERROR( "Failed to export Tilemap [{}].", file );
                        }
                    }
                }
                else
                {
                    ImGui::TextDisabled( "No active scene selected." );
                }

                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( ICON_FA_HAMMER " Build" ) )
            {
                if ( ImGui::MenuItem( ICON_FA_COGS "  Build Settings..." ) )
                {
                    m_BuildModal.Open();
                }

                if ( ImGui::MenuItem( ICON_FA_HAMMER "  Build Standalone" ) )
                {
                    m_BuildModal.InitiateBuild();
                }

                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( ICON_FA_COG " Settings" ) )
            {
                if ( ImGui::TreeNode( "Physics" ) )
                {
                    ImGui::Separator();
                    auto& coreGlobals = CORE_GLOBALS();
                    constexpr float kLabelWidth = 165.f;
                    constexpr float kFieldWidth = 120.f;

                    bool enablePhysics = coreGlobals.IsPhysicsEnabled();
                    DrawMenuControlRow( "Enable Physics", kLabelWidth, 0.f, nullptr, [&]() {
                        if ( ui::ToggleSwitch( "##enable_physics", &enablePhysics ) )
                        {
                            if ( enablePhysics )
                                coreGlobals.EnablePhysics();
                            else
                                coreGlobals.DisablePhysics();
                        }
                    } );

                    float gravity = coreGlobals.GetGravity();
                    DrawMenuControlRow( "Gravity", kLabelWidth, kFieldWidth, nullptr, [&]() {
                        if ( ImGui::InputFloat( "##Gravity", &gravity, 0.1f, 0.1f, "%.1f" ) )
                            coreGlobals.SetGravity( gravity );
                    } );

                    int32_t velocityIterations = coreGlobals.GetVelocityIterations();
                    DrawMenuControlRow( "Velocity Iterations", kLabelWidth, kFieldWidth, nullptr, [&]() {
                        if ( ImGui::InputInt( "##VelocityIterations", &velocityIterations, 1, 1 ) )
                            coreGlobals.SetVelocityIterations( std::max( 1, velocityIterations ) );
                    } );

                    int32_t positionIterations = coreGlobals.GetPositionIterations();
                    DrawMenuControlRow( "Position Iterations", kLabelWidth, kFieldWidth, nullptr, [&]() {
                        if ( ImGui::InputInt( "##PositionIterations", &positionIterations, 1, 1 ) )
                            coreGlobals.SetPositionIterations( std::max( 1, positionIterations ) );
                    } );

                    ImGui::TreePop();
                }

                ImGui::EndMenu();
            }

            if ( ImGui::BeginMenu( ICON_FA_QUESTION_CIRCLE " Help" ) )
            {
                ImGui::EndMenu();
            }

            ImGui::EndMainMenuBar();
        }

        m_BuildModal.Draw();
    }
}
