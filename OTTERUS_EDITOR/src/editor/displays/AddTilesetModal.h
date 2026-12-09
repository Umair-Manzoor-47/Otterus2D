#pragma once

#include <optional>
#include <string>

namespace otterus_resources
{
    struct AssetRecord;
}

namespace otterus_editor
{
    /**
     * @brief Modal dialog for importing a new tileset image or configuring an existing project texture as a tileset.
     */
    class AddTilesetModal
    {
    private:
        enum class SourceMode
        {
            FROM_FILE = 0,
            EXISTING_TEXTURE
        };

        bool m_OpenRequested{ false };
        SourceMode m_SourceMode{ SourceMode::FROM_FILE };
        std::string m_FilePath{};
        std::string m_SelectedTexture{};
        std::string m_TilesetName{};
        int m_TileWidth{ 16 };
        int m_TileHeight{ 16 };
        bool m_PixelArt{ true };
        std::string m_Error{};

    private:
        void Reset();
        void ApplyDefaultsFromRecord( const std::optional<otterus_resources::AssetRecord>& record );
        void LoadExistingTextureDefaults( const std::string& textureName );
        bool ValidateTileDimensions( int texWidth = 0, int texHeight = 0 );
        bool ApplyTilesetMetaAndReload( const otterus_resources::AssetRecord& record );
        bool CreateFromFile( std::string& outTilesetName );
        bool CreateFromExistingTexture( std::string& outTilesetName );

        void DrawFromFileFields();
        void DrawExistingTextureFields();
        void DrawGridPreview();

    public:
        AddTilesetModal() = default;
        ~AddTilesetModal() = default;

        void Open();
        bool Draw( const std::string& currentTileset, std::string& outCreatedTileset );
    };
}
