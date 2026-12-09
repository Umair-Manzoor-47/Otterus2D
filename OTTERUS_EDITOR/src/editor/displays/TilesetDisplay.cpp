#include "TilesetDisplay.h"
#include "editor/scene/SceneManager.h"
#include "editor/tools/ToolManager.h"
#include "editor/utilities/EditorTheme.h"
#include "editor/utilities/ImGuiUtils.h"
#include "editor/utilities/Fonts/IconsFontAwesome5.h"

#include <Core/ECS/MainRegistry.h>
#include <Core/Resources/AssetDatabase.h>
#include <Core/Resources/AssetManager.h>
#include <OtterusUtilities/AssetMeta.h>
#include <OtterusUtilities/OtterusUtilities.h>

#include <algorithm>
#include <imgui.h>

namespace otterus_editor
{
    void TilesetDisplay::OnSceneChanged( const std::shared_ptr<SceneObject>& newScene )
    {
        m_Selection.Reset();
    }

    void TilesetDisplay::DrawToolbar()
    {
        auto& assetManager = ASSET_MANAGER();

        auto tilesets = otterus_utils::GetKeys( assetManager.GetAllTextures(),
            []( const auto& pair ) { return pair.second->IsTileset(); }
        );

        ImGui::Separator();
        if ( ImGui::Button( ICON_FA_PLUS_CIRCLE ) )
        {
            m_AddTilesetModal.Open();
        }
        ui::ItemTooltip( "Add Tileset" );
        ImGui::SameLine();

        ImGui::AlignTextToFramePadding();
        ImGui::TextUnformatted( "Choose Tileset" );
        ImGui::SameLine();

        if ( ImGui::BeginCombo( "##Choose_Tileset", m_Tileset.c_str() ) )
        {
            for ( const auto& tileset : tilesets )
            {
                const bool isSelected = ( m_Tileset == tileset );
                if ( ImGui::Selectable( tileset.c_str(), isSelected ) )
                {
                    if ( m_Tileset != tileset )
                        m_Selection.Reset();

                    m_Tileset = tileset;
                    SCENE_MANAGER().SetCurrentTileset( m_Tileset );
                }
                if ( isSelected )
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }
        ImGui::Separator();
        ImGui::Spacing();
    }

    void TilesetDisplay::ApplyTileSelection( int tileWidth, int tileHeight )
    {
        if ( !m_Selection.IsValid() )
            return;

        int minRow{ -1 }, maxRow{ -1 }, minCol{ -1 }, maxCol{ -1 };
        m_Selection.GetBounds( minRow, maxRow, minCol, maxCol );

        const int colSpan = maxCol - minCol + 1;
        const int rowSpan = maxRow - minRow + 1;
        const glm::vec2 baseTileSize{
            static_cast<float>( tileWidth ),
            static_cast<float>( tileHeight )
        };

        TOOL_MANAGER().SetTileToolSelection( m_Tileset, minCol, minRow, baseTileSize, colSpan, rowSpan );
    }

    void TilesetDisplay::Draw()
    {
        if ( !ImGui::Begin( "Tileset" ) )
        {
            m_Selection.bSelecting = false;
            ImGui::End();
            return;
        }

        DrawToolbar();

        std::string createdTileset;
        if ( m_AddTilesetModal.Draw( m_Tileset, createdTileset ) )
        {
            m_Tileset = std::move( createdTileset );
            m_Selection.Reset();
            SCENE_MANAGER().SetCurrentTileset( m_Tileset );
        }

        if ( m_Tileset.empty() )
        {
            ImGui::End();
            return;
        }

        const auto& texture = ASSET_MANAGER().GetTexture( m_Tileset );
        if ( !texture )
        {
            ImGui::End();
            return;
        }

        int tileWidth = 16;
        int tileHeight = 16;
        if ( const auto record = ASSET_DATABASE().FindByName( otterus_utils::AssetType::TEXTURE, m_Tileset ) )
        {
            if ( record->meta.tileWidth > 0 && record->meta.tileHeight > 0 )
            {
                tileWidth = record->meta.tileWidth;
                tileHeight = record->meta.tileHeight;
            }
        }

        const int textureWidth = texture->GetWidth();
        const int textureHeight = texture->GetHeight();
        const int cols = textureWidth / tileWidth;
        const int rows = textureHeight / tileHeight;

        if ( cols <= 0 || rows <= 0 )
        {
            ImGui::TextDisabled( "Tile size (%dx%d) exceeds texture size (%dx%d).",
                tileWidth, tileHeight, textureWidth, textureHeight );
            ImGui::End();
            return;
        }

        if ( cols > 512 )
        {
            ImGui::TextDisabled( "Tileset has too many columns (%d, max 512). Increase Tile Width.", cols );
            ImGui::End();
            return;
        }

        const ImGuiTableFlags tableFlags = ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollX;
        const float tileBtnScale = std::min( 1.5f, 64.0f / static_cast<float>( std::max( tileWidth, tileHeight ) ) );
        const ImVec2 tileBtnSize{
            static_cast<float>( tileWidth ) * tileBtnScale,
            static_cast<float>( tileHeight ) * tileBtnScale
        };

        if ( m_Selection.IsValid() &&
             ( m_Selection.startRow >= rows || m_Selection.endRow >= rows ||
               m_Selection.startCol >= cols || m_Selection.endCol >= cols ) )
        {
            m_Selection.Reset();
        }

        const bool bSelectionValid = m_Selection.IsValid();
        int minRow{ -1 }, maxRow{ -1 }, minCol{ -1 }, maxCol{ -1 };
        if ( bSelectionValid )
            m_Selection.GetBounds( minRow, maxRow, minCol, maxCol );

        int k{ 0 };
        ImVec2 selRectMin{};
        ImVec2 selRectMax{};
        bool hasSelMin{ false };
        bool hasSelMax{ false };

        if ( ImGui::BeginTable( "Tileset", cols, tableFlags ) )
        {
            for ( int i = 0; i < rows; i++ )
            {
                ImGui::TableNextRow();

                for ( int j = 0; j < cols; j++ )
                {
                    ImGui::TableSetColumnIndex( j );

                    const bool isSelected = bSelectionValid &&
                        i >= minRow && i <= maxRow &&
                        j >= minCol && j <= maxCol;

                    if ( isSelected )
                    {
                        ImGui::TableSetBgColor( ImGuiTableBgTarget_CellBg, ImGui::GetColorU32(
                            THEME_TOKENS().selectionBg ) );
                        ImGui::PushStyleColor( ImGuiCol_Button, THEME_TOKENS().playActiveBg );
                    }

                    const float u0 = static_cast<float>( j * tileWidth ) / static_cast<float>( textureWidth );
                    const float v0 = static_cast<float>( i * tileHeight ) / static_cast<float>( textureHeight );
                    const float u1 = static_cast<float>( ( j + 1 ) * tileWidth ) / static_cast<float>( textureWidth );
                    const float v1 = static_cast<float>( ( i + 1 ) * tileHeight ) / static_cast<float>( textureHeight );

                    ImGui::PushID( k++ );

                    ImGui::ImageButton( "##tile", (ImTextureID)texture->GetID(),
                        tileBtnSize,
                        ImVec2{ u0, v0 }, ImVec2{ u1, v1 } );

                    if ( isSelected )
                    {
                        ImGui::PopStyleColor();
                        if ( i == minRow && j == minCol )
                        {
                            selRectMin = ImGui::GetItemRectMin();
                            hasSelMin = true;
                        }
                        if ( i == maxRow && j == maxCol )
                        {
                            selRectMax = ImGui::GetItemRectMax();
                            hasSelMax = true;
                        }
                    }

                    if ( ImGui::IsItemHovered( ImGuiHoveredFlags_AllowWhenBlockedByActiveItem ) )
                    {
                        if ( ImGui::IsMouseClicked( ImGuiMouseButton_Left ) )
                        {
                            m_Selection.startRow = m_Selection.endRow = i;
                            m_Selection.startCol = m_Selection.endCol = j;
                            m_Selection.bSelecting = true;
                        }
                        else if ( m_Selection.bSelecting && ImGui::IsMouseDown( ImGuiMouseButton_Left ) )
                        {
                            m_Selection.endRow = i;
                            m_Selection.endCol = j;
                        }
                    }

                    ImGui::PopID();
                }
            }

            if ( hasSelMin && hasSelMax )
            {
                ImGui::GetWindowDrawList()->AddRect(
                    selRectMin, selRectMax,
                    ImGui::GetColorU32( THEME_TOKENS().accentTealHover ),
                    2.0f, 0, 2.0f );
            }

            ImGui::EndTable();
        }

        if ( m_Selection.bSelecting &&
             ( ImGui::IsKeyPressed( ImGuiKey_Escape ) || ImGui::IsMouseClicked( ImGuiMouseButton_Right ) ) )
        {
            m_Selection.Reset();
        }
        else if ( m_Selection.bSelecting && !ImGui::IsMouseDown( ImGuiMouseButton_Left ) )
        {
            m_Selection.bSelecting = false;
            ApplyTileSelection( tileWidth, tileHeight );
        }

        ImGui::End();
    }
}
