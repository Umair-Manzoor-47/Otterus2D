#include "AddTilesetModal.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/ImGuiUtils.h"

#include <Core/ECS/MainRegistry.h>
#include <Core/Resources/AssetDatabase.h>
#include <Core/Resources/AssetManager.h>
#include <OtterusFileSystem/Dialogs/FileDialog.h>
#include <OtterusUtilities/AssetMeta.h>
#include <OtterusUtilities/OtterusUtilities.h>
#include <OtterusUtilities/StringUtilities.h>

#include <algorithm>
#include <cfloat>
#include <filesystem>
#include <fmt/format.h>
#include <imgui.h>

namespace fs = std::filesystem;

namespace otterus_editor
{
    namespace
    {
        constexpr const char* POPUP_ID = "Add Tileset";
        constexpr int MIN_TILE_SIZE = 8;
        constexpr int MAX_TILE_SIZE = 512;
        constexpr int DEFAULT_TILE_SIZE = 16;
    }

    void AddTilesetModal::Open()
    {
        Reset();
        m_OpenRequested = true;
    }

    void AddTilesetModal::Reset()
    {
        m_SourceMode = SourceMode::FROM_FILE;
        m_FilePath.clear();
        m_SelectedTexture.clear();
        m_TilesetName.clear();
        m_TileWidth = DEFAULT_TILE_SIZE;
        m_TileHeight = DEFAULT_TILE_SIZE;
        m_PixelArt = true;
        m_Error.clear();
    }

    void AddTilesetModal::ApplyDefaultsFromRecord( const std::optional<otterus_resources::AssetRecord>& record )
    {
        if ( record )
        {
            m_PixelArt = record->meta.pixelArt;
            m_TileWidth = std::clamp( record->meta.tileWidth, MIN_TILE_SIZE, MAX_TILE_SIZE );
            m_TileHeight = std::clamp( record->meta.tileHeight, MIN_TILE_SIZE, MAX_TILE_SIZE );
        }
        else
        {
            m_PixelArt = true;
            m_TileWidth = DEFAULT_TILE_SIZE;
            m_TileHeight = DEFAULT_TILE_SIZE;
        }
    }

    void AddTilesetModal::LoadExistingTextureDefaults( const std::string& textureName )
    {
        m_SelectedTexture = textureName;
        m_Error.clear();
        ApplyDefaultsFromRecord( ASSET_DATABASE().FindByName( otterus_utils::AssetType::TEXTURE, textureName ) );
    }

    bool AddTilesetModal::ValidateTileDimensions( int texWidth, int texHeight )
    {
        if ( m_TileWidth < MIN_TILE_SIZE || m_TileHeight < MIN_TILE_SIZE )
        {
            m_Error = "Tile width and height must be at least 8.";
            return false;
        }

        if ( texWidth > 0 && texHeight > 0 && ( m_TileWidth > texWidth || m_TileHeight > texHeight ) )
        {
            m_Error = fmt::format(
                "Tile size ({}x{}) exceeds texture size ({}x{}).",
                m_TileWidth, m_TileHeight, texWidth, texHeight );
            return false;
        }

        return true;
    }

    bool AddTilesetModal::ApplyTilesetMetaAndReload( const otterus_resources::AssetRecord& record )
    {
        auto& assetDatabase = ASSET_DATABASE();
        auto& assetManager = ASSET_MANAGER();

        otterus_utils::AssetMeta updatedMeta = record.meta;
        updatedMeta.tileset = true;
        updatedMeta.pixelArt = m_PixelArt;
        updatedMeta.tileWidth = m_TileWidth;
        updatedMeta.tileHeight = m_TileHeight;

        if ( !assetDatabase.UpdateMeta( record.meta.uid, updatedMeta ) )
        {
            m_Error = "Failed to save tileset metadata.";
            return false;
        }

        if ( assetManager.HasAsset( record.meta.name, otterus_utils::AssetType::TEXTURE ) )
            assetManager.DeleteTexture( record.meta.name );

        if ( !assetManager.AddTexture( record.meta.name, record.path, m_PixelArt, true ) )
        {
            m_Error = "Failed to load tileset texture.";
            return false;
        }

        return true;
    }

    bool AddTilesetModal::CreateFromFile( std::string& outTilesetName )
    {
        m_Error.clear();

        if ( m_FilePath.empty() )
        {
            m_Error = "Please select an image file.";
            return false;
        }

        std::error_code ec;
        const fs::path srcPath{ m_FilePath };
        if ( !fs::exists( srcPath, ec ) || !fs::is_regular_file( srcPath, ec ) )
        {
            m_Error = "Selected image file does not exist.";
            return false;
        }

        otterus_utils::AssetType detectedType = otterus_utils::AssetType::NO_TYPE;
        if ( !otterus_utils::AssetTypeFromPath( srcPath, detectedType ) ||
             detectedType != otterus_utils::AssetType::TEXTURE )
        {
            m_Error = "Selected file is not a supported image format.";
            return false;
        }

        if ( !ValidateTileDimensions() )
            return false;

        auto& assetDatabase = ASSET_DATABASE();
        auto& assetManager = ASSET_MANAGER();

        if ( const auto existing = assetDatabase.FindByPath( m_FilePath ) )
        {
            if ( const auto loadedTex = assetManager.GetTexture( existing->meta.name ) )
            {
                if ( !ValidateTileDimensions( loadedTex->GetWidth(), loadedTex->GetHeight() ) )
                    return false;
            }

            if ( !ApplyTilesetMetaAndReload( *existing ) )
                return false;

            outTilesetName = existing->meta.name;
            return true;
        }

        const std::string trimmedName = otterus_utils::Trim( m_TilesetName );
        if ( trimmedName.empty() )
        {
            m_Error = "Tileset name cannot be blank.";
            return false;
        }

        if ( !otterus_utils::IsValidFilename( trimmedName ) )
        {
            m_Error = "Name contains invalid filename characters.";
            return false;
        }

        if ( assetManager.HasAsset( trimmedName, otterus_utils::AssetType::TEXTURE ) ||
             assetDatabase.FindByName( otterus_utils::AssetType::TEXTURE, trimmedName ).has_value() )
        {
            m_Error = fmt::format( "A texture named [{}] already exists.", trimmedName );
            return false;
        }

        fs::path targetPath = srcPath;
        if ( !assetDatabase.IsUnderRoot( m_FilePath ) )
        {
            const fs::path texturesDir = fs::path{ assetDatabase.GetRootPath() } / "textures";
            fs::create_directories( texturesDir, ec );
            if ( ec )
            {
                m_Error = fmt::format( "Failed to create textures directory: {}", ec.message() );
                return false;
            }

            targetPath = texturesDir / ( trimmedName + srcPath.extension().string() );
            if ( fs::exists( targetPath, ec ) )
            {
                m_Error = fmt::format( "File [{}] already exists in assets/textures.", targetPath.filename().string() );
                return false;
            }

            fs::copy_file( srcPath, targetPath, ec );
            if ( ec )
            {
                m_Error = fmt::format( "Failed to copy image into assets: {}", ec.message() );
                return false;
            }
        }

        const auto record = assetDatabase.Register( targetPath.generic_string() );
        if ( !record )
        {
            m_Error = "Failed to register image in AssetDatabase.";
            return false;
        }

        if ( !ApplyTilesetMetaAndReload( *record ) )
            return false;

        outTilesetName = record->meta.name;
        return true;
    }

    bool AddTilesetModal::CreateFromExistingTexture( std::string& outTilesetName )
    {
        m_Error.clear();

        if ( m_SelectedTexture.empty() )
        {
            m_Error = "Please select a texture.";
            return false;
        }

        const auto texture = ASSET_MANAGER().GetTexture( m_SelectedTexture );
        if ( !texture )
        {
            m_Error = "Selected texture could not be found.";
            return false;
        }

        if ( !ValidateTileDimensions( texture->GetWidth(), texture->GetHeight() ) )
            return false;

        if ( const auto record = ASSET_DATABASE().FindByName( otterus_utils::AssetType::TEXTURE, m_SelectedTexture ) )
        {
            if ( !ApplyTilesetMetaAndReload( *record ) )
                return false;
        }
        else
        {
            texture->SetIsTileset( true );
        }

        outTilesetName = m_SelectedTexture;
        return true;
    }

    void AddTilesetModal::DrawFromFileFields()
    {
        const auto existingRecord = m_FilePath.empty()
            ? std::nullopt
            : ASSET_DATABASE().FindByPath( m_FilePath );

        ui::PropertyLabel( "Image File" );
        const auto& style = ImGui::GetStyle();
        const float browseWidth =
            ImGui::CalcTextSize( "Browse..." ).x + style.FramePadding.x * 2.0f + style.ItemSpacing.x;
        ImGui::SetNextItemWidth( std::max( 100.f, ImGui::GetContentRegionAvail().x - browseWidth ) );
        ui::InputTextString( "##tileset_path", m_FilePath, ImGuiInputTextFlags_ReadOnly );

        ImGui::SameLine();
        if ( ImGui::Button( "Browse..." ) )
        {
            const std::string& rootPath = ASSET_DATABASE().GetRootPath();
            const char* initialDir = rootPath.empty() ? "./assets/" : rootPath.c_str();
            otterus_filesystem::FileDialog fd{};
            std::string picked = fd.OpenFileDialog(
                "Select Tileset Image",
                initialDir,
                { "*.png", "*.jpg", "*.jpeg", "*.bmp", "*.tga" },
                "Image Files" );

            if ( !picked.empty() )
            {
                const size_t sep = picked.find( '|' );
                if ( sep != std::string::npos )
                    picked = picked.substr( 0, sep );

                m_FilePath = picked;
                m_Error.clear();

                if ( const auto rec = ASSET_DATABASE().FindByPath( m_FilePath ) )
                {
                    m_TilesetName = rec->meta.name;
                    ApplyDefaultsFromRecord( rec );
                }
                else
                {
                    m_TilesetName = fs::path{ m_FilePath }.stem().string();
                }
            }
        }

        ui::PropertyLabel( "Name" );
        const bool nameReadOnly = existingRecord.has_value() ||
            ( !m_FilePath.empty() && ASSET_DATABASE().IsUnderRoot( m_FilePath ) );
        const ImGuiInputTextFlags nameFlags = nameReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
        ImGui::SetNextItemWidth( -FLT_MIN );
        if ( ui::InputTextString( "##tileset_name", m_TilesetName, nameFlags ) && !nameReadOnly )
        {
            m_Error.clear();
        }
    }

    void AddTilesetModal::DrawExistingTextureFields()
    {
        auto allTextures = ASSET_MANAGER().GetAssetKeyNames( otterus_utils::AssetType::TEXTURE );
        std::erase_if( allTextures, []( const std::string& name ) {
            return name == "default" || name == "default_white";
        } );

        if ( m_SelectedTexture.empty() && !allTextures.empty() )
            LoadExistingTextureDefaults( allTextures.front() );

        ui::PropertyLabel( "Texture" );
        ImGui::SetNextItemWidth( -FLT_MIN );
        if ( ImGui::BeginCombo( "##existing_texture", m_SelectedTexture.c_str() ) )
        {
            for ( const auto& texName : allTextures )
            {
                const bool isSelected = ( m_SelectedTexture == texName );
                if ( ImGui::Selectable( texName.c_str(), isSelected ) )
                    LoadExistingTextureDefaults( texName );
                if ( isSelected )
                    ImGui::SetItemDefaultFocus();
            }
            ImGui::EndCombo();
        }
    }

    void AddTilesetModal::DrawGridPreview()
    {
        if ( m_SourceMode == SourceMode::EXISTING_TEXTURE && !m_SelectedTexture.empty() )
        {
            if ( const auto texture = ASSET_MANAGER().GetTexture( m_SelectedTexture ) )
            {
                const int cols = texture->GetWidth() / std::max( 1, m_TileWidth );
                const int rows = texture->GetHeight() / std::max( 1, m_TileHeight );
                ImGui::Spacing();
                ImGui::TextDisabled( "Image: %dx%d px  |  Grid: %d x %d (%d tiles)",
                    texture->GetWidth(), texture->GetHeight(), cols, rows, cols * rows );
            }
        }
        else if ( m_SourceMode == SourceMode::FROM_FILE && !m_FilePath.empty() )
        {
            if ( ASSET_DATABASE().FindByPath( m_FilePath ).has_value() )
            {
                ImGui::Spacing();
                ImGui::TextDisabled( "File is already in assets; its tileset settings will be updated." );
            }
            else if ( !ASSET_DATABASE().IsUnderRoot( m_FilePath ) )
            {
                ImGui::Spacing();
                ImGui::TextDisabled( "File will be copied into assets/textures/." );
            }
        }
    }

    bool AddTilesetModal::Draw( const std::string& currentTileset, std::string& outCreatedTileset )
    {
        if ( m_OpenRequested )
        {
            ImGui::OpenPopup( POPUP_ID );
            m_OpenRequested = false;
        }

        ImGui::SetNextWindowSize( ImVec2{ 440.f, 0.f }, ImGuiCond_Appearing );
        if ( !ImGui::BeginPopupModal( POPUP_ID, nullptr, ImGuiWindowFlags_AlwaysAutoResize ) )
            return false;

        int mode = static_cast<int>( m_SourceMode );
        if ( ImGui::RadioButton( "From File", &mode, static_cast<int>( SourceMode::FROM_FILE ) ) )
        {
            m_SourceMode = SourceMode::FROM_FILE;
            m_Error.clear();
        }
        ImGui::SameLine();
        if ( ImGui::RadioButton( "From Project", &mode, static_cast<int>( SourceMode::EXISTING_TEXTURE ) ) )
        {
            m_SourceMode = SourceMode::EXISTING_TEXTURE;
            m_Error.clear();
            if ( m_SelectedTexture.empty() && !currentTileset.empty() )
                LoadExistingTextureDefaults( currentTileset );
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if ( ui::BeginPropertyTable( "##AddTilesetProps" ) )
        {
            if ( m_SourceMode == SourceMode::FROM_FILE )
                DrawFromFileFields();
            else
                DrawExistingTextureFields();

            auto drawTileDimension = [&]( const char* label, const char* id, int& value ) {
                ui::PropertyLabel( label );
                ImGui::SetNextItemWidth( -FLT_MIN );
                if ( ImGui::InputInt( id, &value, MIN_TILE_SIZE, MIN_TILE_SIZE ) )
                {
                    value = std::clamp( value, MIN_TILE_SIZE, MAX_TILE_SIZE );
                    m_Error.clear();
                }
            };

            drawTileDimension( "Tile Width", "##tile_width", m_TileWidth );
            drawTileDimension( "Tile Height", "##tile_height", m_TileHeight );

            ui::PropertyLabel( "Pixel Art" );
            ui::ToggleSwitch( "##tileset_pixel_art", &m_PixelArt );

            ui::EndPropertyTable();
        }

        DrawGridPreview();

        if ( !m_Error.empty() )
        {
            ImGui::Spacing();
            ImGui::TextColored( THEME_TOKENS().errorColor, "%s", m_Error.c_str() );
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        bool created = false;
        const char* confirmLabel = ( m_SourceMode == SourceMode::EXISTING_TEXTURE ) ? "Save Tileset" : "Create Tileset";
        if ( ImGui::Button( confirmLabel ) )
        {
            created = ( m_SourceMode == SourceMode::FROM_FILE )
                ? CreateFromFile( outCreatedTileset )
                : CreateFromExistingTexture( outCreatedTileset );

            if ( created )
                ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();
        if ( ImGui::Button( "Cancel" ) )
        {
            m_Error.clear();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
        return created;
    }
}
