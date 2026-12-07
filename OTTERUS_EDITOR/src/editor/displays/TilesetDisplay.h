#pragma once

#include "IDisplay.h"
#include <string>

namespace otterus_editor {

class TilesetDisplay : public IDisplay {
private:
    enum class TilesetSourceMode
    {
        FROM_FILE = 0,
        EXISTING_TEXTURE
    };

    std::string m_Tileset{ "" };
    int m_Selected{ -1 };

    bool m_OpenAddPopup{ false };
    TilesetSourceMode m_SourceMode{ TilesetSourceMode::FROM_FILE };
    std::string m_FilePath{ "" };
    std::string m_SelectedTexture{ "" };
    std::string m_TilesetName{ "" };
    int m_TileWidth{ 16 };
    int m_TileHeight{ 16 };
    bool m_PixelArt{ true };
    std::string m_PopupError{ "" };

private:
    void ResetAddPopup();
    void LoadExistingTextureDefaults( const std::string& textureName );
    void DrawAddTilesetPopup();
    bool CreateTilesetFromFile();
    bool CreateTilesetFromExistingTexture();

protected:
    virtual void DrawToolbar() override;

public:
    TilesetDisplay()  = default;
    ~TilesetDisplay() = default;

    virtual void Draw() override;

    inline void SetTileset(const std::string& tileset) { m_Tileset = tileset; }
    inline const std::string& GetTileset() const { return m_Tileset; }

};

}