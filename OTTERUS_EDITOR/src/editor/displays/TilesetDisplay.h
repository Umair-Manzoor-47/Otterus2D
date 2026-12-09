#pragma once

#include "AddTilesetModal.h"
#include "IDisplay.h"
#include <algorithm>
#include <string>

namespace otterus_editor
{
    class TilesetDisplay : public IDisplay
    {
    private:
        struct TableSelection
        {
            int startRow{ -1 };
            int startCol{ -1 };
            int endRow{ -1 };
            int endCol{ -1 };
            bool bSelecting{ false };

            bool IsValid() const { return startRow != -1 && startCol != -1 && endRow != -1 && endCol != -1; }
            void Reset()
            {
                startRow = startCol = endRow = endCol = -1;
                bSelecting = false;
            }
            void GetBounds( int& minRow, int& maxRow, int& minCol, int& maxCol ) const
            {
                minRow = std::min( startRow, endRow );
                maxRow = std::max( startRow, endRow );
                minCol = std::min( startCol, endCol );
                maxCol = std::max( startCol, endCol );
            }
        };

        TableSelection m_Selection{};
        std::string m_Tileset{ "" };
        AddTilesetModal m_AddTilesetModal{};

    private:
        void ApplyTileSelection( int tileWidth, int tileHeight );

    protected:
        virtual void DrawToolbar() override;

    public:
        TilesetDisplay() = default;
        ~TilesetDisplay() = default;

        virtual void Draw() override;
        virtual void OnSceneChanged( const std::shared_ptr<SceneObject>& newScene ) override;

        inline void SetTileset( const std::string& tileset )
        {
            if ( m_Tileset != tileset )
            {
                m_Tileset = tileset;
                m_Selection.Reset();
            }
        }
        inline const std::string& GetTileset() const { return m_Tileset; }
    };
}
