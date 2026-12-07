#include "TilesetDisplay.h"
#include "editor/scene/SceneManager.h"
#include "editor/tools/ToolManager.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/ImGuiUtils.h"
#include "editor/utilities/Fonts/IconsFontAwesome5.h"

#include <Core/ECS/MainRegistry.h>
#include <Core/Resources/AssetDatabase.h>
#include <Core/Resources/AssetManager.h>
#include <Logger/Logger.h>
#include <OtterusFileSystem/Dialogs/FileDialog.h>
#include <OtterusUtilities/AssetMeta.h>
#include <OtterusUtilities/OtterusUtilities.h>
#include <OtterusUtilities/StringUtilities.h>

#include <algorithm>
#include <cfloat>
#include <cstring>
#include <filesystem>
#include <fmt/format.h>
#include <imgui.h>

namespace fs = std::filesystem;

namespace otterus_editor {

    void TilesetDisplay::ResetAddPopup()
    {
        m_SourceMode = TilesetSourceMode::FROM_FILE;
        m_FilePath.clear();
        m_SelectedTexture.clear();
        m_TilesetName.clear();
        m_TileWidth = 16;
        m_TileHeight = 16;
        m_PixelArt = true;
        m_PopupError.clear();
    }

    void TilesetDisplay::LoadExistingTextureDefaults( const std::string& textureName )
    {
        m_SelectedTexture = textureName;
        m_PopupError.clear();

        if ( const auto record = ASSET_DATABASE().FindByName( otterus_utils::AssetType::TEXTURE, textureName ) )
        {
            m_PixelArt = record->meta.pixelArt;
            m_TileWidth = std::clamp( record->meta.tileWidth, 8, 512 );
            m_TileHeight = std::clamp( record->meta.tileHeight, 8, 512 );
        }
        else
        {
            m_PixelArt = true;
            m_TileWidth = 16;
            m_TileHeight = 16;
        }
    }

    bool TilesetDisplay::CreateTilesetFromFile()
    {
        m_PopupError.clear();

        if ( m_FilePath.empty() )
        {
            m_PopupError = "Please select an image file.";
            return false;
        }

        std::error_code ec;
        const fs::path srcPath{ m_FilePath };
        if ( !fs::exists( srcPath, ec ) || !fs::is_regular_file( srcPath, ec ) )
        {
            m_PopupError = "Selected image file does not exist.";
            return false;
        }

        otterus_utils::AssetType detectedType = otterus_utils::AssetType::NO_TYPE;
        if ( !otterus_utils::AssetTypeFromPath( srcPath, detectedType ) ||
             detectedType != otterus_utils::AssetType::TEXTURE )
        {
            m_PopupError = "Selected file is not a supported image format.";
            return false;
        }

        if ( m_TileWidth < 8 || m_TileHeight < 8 )
        {
            m_PopupError = "Tile width and height must be at least 8.";
            return false;
        }

        auto& assetDatabase = ASSET_DATABASE();
        auto& assetManager = ASSET_MANAGER();

        // If this file is already registered in AssetDatabase, update its tileset metadata in place.
        if ( const auto existing = assetDatabase.FindByPath( m_FilePath ) )
        {
            if ( const auto loadedTex = assetManager.GetTexture( existing->meta.name ) )
            {
                if ( m_TileWidth > loadedTex->GetWidth() || m_TileHeight > loadedTex->GetHeight() )
                {
                    m_PopupError = fmt::format(
                        "Tile size ({}x{}) exceeds texture size ({}x{}).",
                        m_TileWidth, m_TileHeight, loadedTex->GetWidth(), loadedTex->GetHeight() );
                    return false;
                }
            }

            otterus_utils::AssetMeta updatedMeta = existing->meta;
            updatedMeta.tileset = true;
            updatedMeta.pixelArt = m_PixelArt;
            updatedMeta.tileWidth = m_TileWidth;
            updatedMeta.tileHeight = m_TileHeight;

            if ( !assetDatabase.UpdateMeta( existing->meta.uid, updatedMeta ) )
            {
                m_PopupError = "Failed to save tileset metadata.";
                return false;
            }

            if ( assetManager.HasAsset( existing->meta.name, otterus_utils::AssetType::TEXTURE ) )
                assetManager.DeleteTexture( existing->meta.name );

            if ( !assetManager.AddTexture( existing->meta.name, existing->path, m_PixelArt, true ) )
            {
                m_PopupError = "Failed to load texture into AssetManager.";
                return false;
            }

            m_Tileset = existing->meta.name;
            m_Selected = -1;
            SCENE_MANAGER().SetCurrentTileset( m_Tileset );
            return true;
        }

        const std::string trimmedName = otterus_utils::Trim( m_TilesetName );
        if ( trimmedName.empty() )
        {
            m_PopupError = "Tileset name cannot be blank.";
            return false;
        }

        if ( !otterus_utils::IsValidFilename( trimmedName ) )
        {
            m_PopupError = "Name contains invalid filename characters.";
            return false;
        }

        if ( assetManager.HasAsset( trimmedName, otterus_utils::AssetType::TEXTURE ) ||
             assetDatabase.FindByName( otterus_utils::AssetType::TEXTURE, trimmedName ).has_value() )
        {
            m_PopupError = fmt::format( "A texture named [{}] already exists.", trimmedName );
            return false;
        }

        fs::path targetPath = srcPath;
        if ( !assetDatabase.IsUnderRoot( m_FilePath ) )
        {
            const fs::path texturesDir = fs::path{ assetDatabase.GetRootPath() } / "textures";
            fs::create_directories( texturesDir, ec );
            if ( ec )
            {
                m_PopupError = fmt::format( "Failed to create textures directory: {}", ec.message() );
                return false;
            }

            targetPath = texturesDir / ( trimmedName + srcPath.extension().string() );
            if ( fs::exists( targetPath, ec ) )
            {
                m_PopupError = fmt::format( "File [{}] already exists in assets/textures.", targetPath.filename().string() );
                return false;
            }

            fs::copy_file( srcPath, targetPath, ec );
            if ( ec )
            {
                m_PopupError = fmt::format( "Failed to copy image into assets: {}", ec.message() );
                return false;
            }
        }

        const auto record = assetDatabase.Register( targetPath.generic_string() );
        if ( !record )
        {
            m_PopupError = "Failed to register image in AssetDatabase.";
            return false;
        }

        otterus_utils::AssetMeta updatedMeta = record->meta;
        updatedMeta.tileset = true;
        updatedMeta.pixelArt = m_PixelArt;
        updatedMeta.tileWidth = m_TileWidth;
        updatedMeta.tileHeight = m_TileHeight;

        if ( !assetDatabase.UpdateMeta( record->meta.uid, updatedMeta ) )
        {
            m_PopupError = "Failed to write tileset metadata.";
            return false;
        }

        if ( assetManager.HasAsset( record->meta.name, otterus_utils::AssetType::TEXTURE ) )
            assetManager.DeleteTexture( record->meta.name );

        if ( !assetManager.AddTexture( record->meta.name, record->path, m_PixelArt, true ) )
        {
            m_PopupError = "Failed to load tileset texture.";
            return false;
        }

        m_Tileset = record->meta.name;
        m_Selected = -1;
        SCENE_MANAGER().SetCurrentTileset( m_Tileset );
        return true;
    }

    bool TilesetDisplay::CreateTilesetFromExistingTexture()
    {
        m_PopupError.clear();

        if ( m_SelectedTexture.empty() )
        {
            m_PopupError = "Please select a texture.";
            return false;
        }

        if ( m_TileWidth < 8 || m_TileHeight < 8 )
        {
            m_PopupError = "Tile width and height must be at least 8.";
            return false;
        }

        auto& assetManager = ASSET_MANAGER();
        auto& assetDatabase = ASSET_DATABASE();

        const auto texture = assetManager.GetTexture( m_SelectedTexture );
        if ( !texture )
        {
            m_PopupError = "Selected texture could not be found.";
            return false;
        }

        if ( m_TileWidth > texture->GetWidth() || m_TileHeight > texture->GetHeight() )
        {
            m_PopupError = fmt::format(
                "Tile size ({}x{}) exceeds texture size ({}x{}).",
                m_TileWidth, m_TileHeight, texture->GetWidth(), texture->GetHeight() );
            return false;
        }

        if ( const auto record = assetDatabase.FindByName( otterus_utils::AssetType::TEXTURE, m_SelectedTexture ) )
        {
            otterus_utils::AssetMeta updatedMeta = record->meta;
            updatedMeta.tileset = true;
            updatedMeta.pixelArt = m_PixelArt;
            updatedMeta.tileWidth = m_TileWidth;
            updatedMeta.tileHeight = m_TileHeight;

            if ( !assetDatabase.UpdateMeta( record->meta.uid, updatedMeta ) )
            {
                m_PopupError = "Failed to save tileset metadata.";
                return false;
            }

            if ( assetManager.DeleteTexture( m_SelectedTexture ) )
            {
                if ( !assetManager.AddTexture( record->meta.name, record->path, m_PixelArt, true ) )
                {
                    m_PopupError = "Failed to reload tileset texture.";
                    return false;
                }
            }
            else
            {
                texture->SetIsTileset( true );
            }
        }
        else
        {
            texture->SetIsTileset( true );
        }

        m_Tileset = m_SelectedTexture;
        m_Selected = -1;
        SCENE_MANAGER().SetCurrentTileset( m_Tileset );
        return true;
    }

    void TilesetDisplay::DrawAddTilesetPopup()
    {
        if ( m_OpenAddPopup )
        {
            ImGui::OpenPopup( "Add Tileset" );
            m_OpenAddPopup = false;
        }

        ImGui::SetNextWindowSize( ImVec2{ 440.f, 0.f }, ImGuiCond_Appearing );
        if ( !ImGui::BeginPopupModal( "Add Tileset", nullptr, ImGuiWindowFlags_AlwaysAutoResize ) )
            return;

        // Source selector
        int mode = static_cast<int>( m_SourceMode );
        if ( ImGui::RadioButton( "From File", &mode, static_cast<int>( TilesetSourceMode::FROM_FILE ) ) )
        {
            m_SourceMode = TilesetSourceMode::FROM_FILE;
            m_PopupError.clear();
        }
        ImGui::SameLine();
        if ( ImGui::RadioButton( "From Project", &mode, static_cast<int>( TilesetSourceMode::EXISTING_TEXTURE ) ) )
        {
            m_SourceMode = TilesetSourceMode::EXISTING_TEXTURE;
            m_PopupError.clear();
            if ( m_SelectedTexture.empty() && !m_Tileset.empty() )
                LoadExistingTextureDefaults( m_Tileset );
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        if ( ui::BeginPropertyTable( "##AddTilesetProps" ) )
        {
            if ( m_SourceMode == TilesetSourceMode::FROM_FILE )
            {
                const auto existingRecord = m_FilePath.empty()
                    ? std::nullopt
                    : ASSET_DATABASE().FindByPath( m_FilePath );

                ui::PropertyLabel( "Image File" );
                const float browseWidth = ImGui::CalcTextSize( "Browse..." ).x + ImGui::GetStyle().FramePadding.x * 2.0f + ImGui::GetStyle().ItemSpacing.x;
                ImGui::SetNextItemWidth( std::max( 100.f, ImGui::GetContentRegionAvail().x - browseWidth ) );
                char pathBuf[ 512 ]{};
                std::strncpy( pathBuf, m_FilePath.c_str(), sizeof( pathBuf ) - 1 );
                ImGui::InputText( "##tileset_path", pathBuf, sizeof( pathBuf ), ImGuiInputTextFlags_ReadOnly );

                ImGui::SameLine();
                if ( ImGui::Button( "Browse..." ) )
                {
                    otterus_filesystem::FileDialog fd{};
                    std::string picked = fd.OpenFileDialog(
                        "Select Tileset Image",
                        "./assets/",
                        { "*.png", "*.jpg", "*.jpeg", "*.bmp", "*.tga" },
                        "Image Files" );

                    if ( !picked.empty() )
                    {
                        const size_t sep = picked.find( '|' );
                        if ( sep != std::string::npos )
                            picked = picked.substr( 0, sep );

                        m_FilePath = picked;
                        m_PopupError.clear();

                        if ( const auto rec = ASSET_DATABASE().FindByPath( m_FilePath ) )
                        {
                            m_TilesetName = rec->meta.name;
                            m_PixelArt = rec->meta.pixelArt;
                            m_TileWidth = std::clamp( rec->meta.tileWidth, 8, 512 );
                            m_TileHeight = std::clamp( rec->meta.tileHeight, 8, 512 );
                        }
                        else
                        {
                            m_TilesetName = fs::path{ m_FilePath }.stem().string();
                        }
                    }
                }

                ui::PropertyLabel( "Name" );
                char nameBuf[ 256 ]{};
                std::strncpy( nameBuf, m_TilesetName.c_str(), sizeof( nameBuf ) - 1 );
                const bool nameReadOnly = existingRecord.has_value() ||
                    ( !m_FilePath.empty() && ASSET_DATABASE().IsUnderRoot( m_FilePath ) );
                ImGuiInputTextFlags nameFlags = nameReadOnly ? ImGuiInputTextFlags_ReadOnly : ImGuiInputTextFlags_None;
                ImGui::SetNextItemWidth( -FLT_MIN );
                if ( ImGui::InputText( "##tileset_name", nameBuf, sizeof( nameBuf ), nameFlags ) && !nameReadOnly )
                {
                    m_TilesetName = nameBuf;
                    m_PopupError.clear();
                }
            }
            else
            {
                auto& assetManager = ASSET_MANAGER();
                auto allTextures = assetManager.GetAssetKeyNames( otterus_utils::AssetType::TEXTURE );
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

            ui::PropertyLabel( "Tile Width" );
            ImGui::SetNextItemWidth( -FLT_MIN );
            if ( ImGui::InputInt( "##tile_width", &m_TileWidth, 8, 8 ) )
            {
                m_TileWidth = std::clamp( m_TileWidth, 8, 512 );
                m_PopupError.clear();
            }

            ui::PropertyLabel( "Tile Height" );
            ImGui::SetNextItemWidth( -FLT_MIN );
            if ( ImGui::InputInt( "##tile_height", &m_TileHeight, 8, 8 ) )
            {
                m_TileHeight = std::clamp( m_TileHeight, 8, 512 );
                m_PopupError.clear();
            }

            ui::PropertyLabel( "Pixel Art" );
            ui::ToggleSwitch( "##tileset_pixel_art", &m_PixelArt );

            ui::EndPropertyTable();
        }

        if ( m_SourceMode == TilesetSourceMode::EXISTING_TEXTURE && !m_SelectedTexture.empty() )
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
        else if ( m_SourceMode == TilesetSourceMode::FROM_FILE && !m_FilePath.empty() )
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

        if ( !m_PopupError.empty() )
        {
            ImGui::Spacing();
            ImGui::TextColored( THEME_TOKENS().errorColor, "%s", m_PopupError.c_str() );
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        const char* confirmLabel = ( m_SourceMode == TilesetSourceMode::EXISTING_TEXTURE ) ? "Save Tileset" : "Create Tileset";
        if ( ImGui::Button( confirmLabel ) )
        {
            const bool created = ( m_SourceMode == TilesetSourceMode::FROM_FILE )
                ? CreateTilesetFromFile()
                : CreateTilesetFromExistingTexture();

            if ( created )
                ImGui::CloseCurrentPopup();
        }

        ImGui::SameLine();
        if ( ImGui::Button( "Cancel" ) )
        {
            m_PopupError.clear();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    void TilesetDisplay::DrawToolbar() {
        auto& assetManager = ASSET_MANAGER();

        auto tilesets = otterus_utils::GetKeys(assetManager.GetAllTextures(),
            [](const auto& pair) { return pair.second->IsTileset(); }
        );

        ImGui::Separator();
        if (ImGui::Button(ICON_FA_PLUS_CIRCLE))
        {
            ResetAddPopup();
            m_OpenAddPopup = true;
        }
        ui::ItemTooltip("Add Tileset");
        ImGui::SameLine();

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted("Choose Tileset");
        ImGui::SameLine();

        if (ImGui::BeginCombo("##Choose_Tileset", m_Tileset.c_str())) {
            for (const auto& tileset : tilesets) {
                bool isSelected = m_Tileset == tileset;
                if (ImGui::Selectable(tileset.c_str(), isSelected))
                {
                    if (m_Tileset != tileset)
                    {
                        m_Selected = -1;
                    }
                    m_Tileset = tileset;
                    SCENE_MANAGER().SetCurrentTileset(m_Tileset);
                }
                if (isSelected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }
        ImGui::Separator();
        ImGui::Spacing();
    }

    void TilesetDisplay::Draw() {

        if (!ImGui::Begin("Tileset")) {
            ImGui::End();
            return;
        }

        DrawToolbar();
        DrawAddTilesetPopup();

        if (m_Tileset.empty()) {
            ImGui::End();
            return;
        }

        const auto& texture = ASSET_MANAGER().GetTexture(m_Tileset);
        if (!texture) {
            ImGui::End();
            return;
        }

        int tileWidth = 16;
        int tileHeight = 16;
        if (const auto record = ASSET_DATABASE().FindByName(otterus_utils::AssetType::TEXTURE, m_Tileset))
        {
            if (record->meta.tileWidth > 0 && record->meta.tileHeight > 0)
            {
                tileWidth = record->meta.tileWidth;
                tileHeight = record->meta.tileHeight;
            }
        }

        int textureWidth = texture->GetWidth();
        int textureHeight = texture->GetHeight();

        int cols = textureWidth / tileWidth;
        int rows = textureHeight / tileHeight;

        if (cols <= 0 || rows <= 0) {
            ImGui::TextDisabled("Tile size (%dx%d) exceeds texture size (%dx%d).",
                tileWidth, tileHeight, textureWidth, textureHeight);
            ImGui::End();
            return;
        }

        if (cols > 512) {
            ImGui::TextDisabled("Tileset has too many columns (%d, max 512). Increase Tile Width.", cols);
            ImGui::End();
            return;
        }

        ImGuiTableFlags tableFlags{ 0 };
        tableFlags |= ImGuiTableFlags_SizingFixedFit;
        tableFlags |= ImGuiTableFlags_ScrollX;

        const float tileBtnScale = std::min(1.5f, 64.0f / static_cast<float>(std::max(tileWidth, tileHeight)));
        const ImVec2 tileBtnSize{
            static_cast<float>(tileWidth) * tileBtnScale,
            static_cast<float>(tileHeight) * tileBtnScale
        };

        int k{ 0 }, id{ 0 };

        if (ImGui::BeginTable("Tileset", cols, tableFlags)) {
            for (int i = 0; i < rows; i++) {
                ImGui::TableNextRow();

                for (int j = 0; j < cols; j++) {
                    ImGui::TableSetColumnIndex(j);

                    if (m_Selected == id) {
                        ImGui::TableSetBgColor(ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(
                            THEME_TOKENS().selectionBg));
                    }

                    // Normalized UVs [0.0, 1.0] for this specific tile
                    float u0 = static_cast<float>(j * tileWidth) / static_cast<float>(textureWidth);
                    float v0 = static_cast<float>(i * tileHeight) / static_cast<float>(textureHeight);
                    float u1 = static_cast<float>((j + 1) * tileWidth) / static_cast<float>(textureWidth);
                    float v1 = static_cast<float>((i + 1) * tileHeight) / static_cast<float>(textureHeight);

                    ImGui::PushID(k++);

                    if (ImGui::ImageButton("##tile", (ImTextureID)texture->GetID(),
                        tileBtnSize,
                        ImVec2{ u0, v0 }, ImVec2{ u1, v1 }))
                    {
                        m_Selected = id;
                        TOOL_MANAGER().SetTileToolStartCoords(j, i);
                    }

                    ImGui::PopID();

                    ++id;
                }
            }

            ImGui::EndTable();
        }

        ImGui::End();
    }
}
