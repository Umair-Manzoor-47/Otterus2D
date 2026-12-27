#include "BuildModal.h"
#include "editor/build/GameExporter.h"
#include "editor/scene/SceneManager.h"
#include "editor/scene/SceneObject.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/ImGuiUtils.h"
#include "editor/utilities/Fonts/IconsFontAwesome5.h"

#include <Core/ECS/MainRegistry.h>
#include <Core/Resources/AssetDatabase.h>
#include <OtterusFileSystem/Dialogs/FileDialog.h>
#include <OtterusUtilities/StringUtilities.h>

#include <algorithm>
#include <cfloat>
#include <imgui.h>

namespace otterus_editor
{
    void BuildModal::ClearFeedback()
    {
        m_Error.clear();
        m_StatusMessage.clear();
    }

    void BuildModal::SyncDefaultsFromActiveScene()
    {
        if ( auto currentScene = SCENE_MANAGER().GetCurrentScene() )
        {
            if ( m_Settings.config.startScene.empty() && currentScene->HasFilePath() )
            {
                m_Settings.config.startScene = currentScene->GetFilePath();
            }
        }
    }

    void BuildModal::Open()
    {
        SyncDefaultsFromActiveScene();
        ClearFeedback();
        m_OpenRequested = true;
    }

    bool BuildModal::ValidateSettings()
    {
        m_Error.clear();

        const std::string trimmedName = otterus_utils::Trim( m_Settings.config.title );
        if ( trimmedName.empty() )
        {
            m_Error = "Game Name cannot be empty.";
            return false;
        }

        if ( !otterus_utils::IsValidFilename( trimmedName ) )
        {
            m_Error = "Game Name contains invalid filename characters.";
            return false;
        }

        if ( otterus_utils::Trim( m_Settings.config.startScene ).empty() )
        {
            m_Error = "Please select a Start Scene (.otscene).";
            return false;
        }

        if ( otterus_utils::Trim( m_Settings.config.entryScript ).empty() )
        {
            m_Error = "Please select an Entry Script (.lua).";
            return false;
        }

        if ( otterus_utils::Trim( m_Settings.outputDirectory ).empty() )
        {
            m_Error = "Please select an Output Folder.";
            return false;
        }

        if ( m_Settings.config.windowWidth < otterus_core::GameConfig::MIN_WINDOW_WIDTH ||
             m_Settings.config.windowHeight < otterus_core::GameConfig::MIN_WINDOW_HEIGHT )
        {
            m_Error = "Window resolution must be at least 320x240.";
            return false;
        }

        return true;
    }

    bool BuildModal::InitiateBuild()
    {
        SyncDefaultsFromActiveScene();

        if ( !ValidateSettings() )
        {
            m_StatusMessage.clear();
            m_OpenRequested = true;
            return false;
        }

        // TODO(build): Run GameExporter::Export asynchronously with progress feedback once asset folders grow large.
        const BuildResult result = GameExporter::Export( m_Settings );
        if ( !result.success )
        {
            m_StatusMessage.clear();
            m_Error = result.message;
            m_OpenRequested = true;
            return false;
        }

        m_Error.clear();
        m_StatusMessage = result.message;
        return true;
    }

    bool BuildModal::DrawPathRow( const char* label, const char* inputId, const char* buttonId,
                                  std::string& value, const char* tooltip, const char* dialogTitle,
                                  const std::vector<const char*>& filters, const char* filterDesc )
    {
        bool changed = false;
        ui::PropertyLabel( label );

        const auto& style = ImGui::GetStyle();
        const float browseWidth =
            ImGui::CalcTextSize( "Browse..." ).x + style.FramePadding.x * 2.0f + style.ItemSpacing.x;

        ImGui::SetNextItemWidth( std::max( 120.f, ImGui::GetContentRegionAvail().x - browseWidth ) );
        changed |= ui::InputTextString( inputId, value );
        ui::ItemTooltip( tooltip );

        ImGui::SameLine();
        if ( ImGui::Button( buttonId ) )
        {
            otterus_filesystem::FileDialog fd{};
            std::string picked;

            if ( filters.empty() )
            {
                picked = fd.SelectFolderDialog( dialogTitle, value );
            }
            else
            {
                const std::string& rootPath = ASSET_DATABASE().GetRootPath();
                const std::string defaultDir = rootPath.empty() ? "./assets/" : rootPath;
                picked = fd.OpenFileDialog( dialogTitle, defaultDir, filters, filterDesc );
            }

            if ( !picked.empty() )
            {
                const size_t sep = picked.find( '|' );
                if ( sep != std::string::npos )
                    picked = picked.substr( 0, sep );
                value = picked;
                changed = true;
            }
        }

        return changed;
    }

    bool BuildModal::DrawGameSection()
    {
        bool changed = false;

        ImGui::TextDisabled( "Game" );
        ImGui::Separator();

        if ( ui::BeginPropertyTable( "##BuildGameProps" ) )
        {
            ui::PropertyLabel( "Game Name" );
            changed |= ui::InputTextString( "##build_game_name", m_Settings.config.title );
            ui::ItemTooltip( "Window title and standalone executable name." );

            changed |= DrawPathRow(
                "Start Scene",
                "##build_start_scene",
                "Browse...##start_scene",
                m_Settings.config.startScene,
                "Initial .otscene file loaded when the standalone game launches.",
                "Select Start Scene",
                { "*.otscene" },
                "Otterus Scene" );

            changed |= DrawPathRow(
                "Entry Script",
                "##build_entry_script",
                "Browse...##entry_script",
                m_Settings.config.entryScript,
                "Main Lua script executed on startup.",
                "Select Entry Script",
                { "*.lua" },
                "Lua Script" );

            ui::EndPropertyTable();
        }

        return changed;
    }

    bool BuildModal::DrawWindowSection()
    {
        bool changed = false;

        ImGui::Spacing();
        ImGui::TextDisabled( "Window" );
        ImGui::Separator();

        if ( ui::BeginPropertyTable( "##BuildWindowProps" ) )
        {
            ui::PropertyLabel( "Width" );
            if ( ImGui::InputInt( "##build_win_w", &m_Settings.config.windowWidth, 16, 64 ) )
            {
                m_Settings.config.windowWidth = std::max( otterus_core::GameConfig::MIN_WINDOW_WIDTH, m_Settings.config.windowWidth );
                changed = true;
            }

            ui::PropertyLabel( "Height" );
            if ( ImGui::InputInt( "##build_win_h", &m_Settings.config.windowHeight, 16, 64 ) )
            {
                m_Settings.config.windowHeight = std::max( otterus_core::GameConfig::MIN_WINDOW_HEIGHT, m_Settings.config.windowHeight );
                changed = true;
            }

            ui::PropertyLabel( "Fullscreen" );
            changed |= ui::ToggleSwitch( "##build_fullscreen", &m_Settings.config.fullscreen );

            ui::PropertyLabel( "Resizable" );
            changed |= ui::ToggleSwitch( "##build_resizable", &m_Settings.config.resizable );

            ui::PropertyLabel( "VSync" );
            changed |= ui::ToggleSwitch( "##build_vsync", &m_Settings.config.vsync );

            ui::EndPropertyTable();
        }

        return changed;
    }

    bool BuildModal::DrawOutputSection()
    {
        bool changed = false;

        ImGui::Spacing();
        ImGui::TextDisabled( "Output" );
        ImGui::Separator();

        if ( ui::BeginPropertyTable( "##BuildOutputProps" ) )
        {
            changed |= DrawPathRow(
                "Output Folder",
                "##build_output_dir",
                "Browse...##output_dir",
                m_Settings.outputDirectory,
                "Destination folder for the standalone build.",
                "Select Build Output Folder" );

            ui::PropertyLabel( "Configuration" );
            if ( ImGui::BeginCombo( "##build_config", ToString( m_Settings.configuration ) ) )
            {
                constexpr BuildConfiguration configs[] = {
                    BuildConfiguration::Release,
                    BuildConfiguration::Debug
                };
                for ( BuildConfiguration cfg : configs )
                {
                    const bool isSelected = ( m_Settings.configuration == cfg );
                    if ( ImGui::Selectable( ToString( cfg ), isSelected ) )
                    {
                        m_Settings.configuration = cfg;
                        changed = true;
                    }
                    if ( isSelected )
                        ImGui::SetItemDefaultFocus();
                }
                ImGui::EndCombo();
            }

            ui::EndPropertyTable();
        }

        return changed;
    }

    void BuildModal::Draw()
    {
        if ( m_OpenRequested )
        {
            ImGui::OpenPopup( POPUP_ID );
            m_OpenRequested = false;
        }

        ImGui::SetNextWindowPos(
            ImGui::GetMainViewport()->GetCenter(),
            ImGuiCond_Appearing,
            ImVec2{ 0.5f, 0.5f } );
        ImGui::SetNextWindowSizeConstraints(
            ImVec2{ MODAL_WIDTH, 0.f },
            ImVec2{ MODAL_WIDTH, FLT_MAX } );
        if ( !ImGui::BeginPopupModal( POPUP_ID, nullptr, ImGuiWindowFlags_AlwaysAutoResize ) )
            return;

        bool modified = false;
        modified |= DrawGameSection();
        modified |= DrawWindowSection();
        modified |= DrawOutputSection();

        if ( modified )
            ClearFeedback();

        if ( !m_Error.empty() )
        {
            ImGui::Spacing();
            ImGui::PushStyleColor( ImGuiCol_Text, THEME_TOKENS().errorColor );
            ImGui::TextWrapped( "%s", m_Error.c_str() );
            ImGui::PopStyleColor();
        }
        else if ( !m_StatusMessage.empty() )
        {
            ImGui::Spacing();
            ImGui::PushStyleColor( ImGuiCol_Text, THEME_TOKENS().highlightText );
            ImGui::TextWrapped( "%s", m_StatusMessage.c_str() );
            ImGui::PopStyleColor();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if ( ui::ActiveButton( ICON_FA_HAMMER "  Build" ) )
        {
            InitiateBuild();
        }

        ImGui::SameLine();
        if ( ImGui::Button( "Close" ) )
        {
            ClearFeedback();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}
