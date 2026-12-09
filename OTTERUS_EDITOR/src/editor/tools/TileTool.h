#pragma once
#include <memory>

#include "AbstractTool.h"
#include "Core/ECS/Entity.h"

namespace otterus_rendering{ class SpriteBatchRenderer; }

namespace otterus_editor
{
    class TileTool : public  AbstractTool
    {
    private:
        glm::vec2 m_MouseRect;
        glm::vec2 m_GridCoords;

        int m_SelectionCols{ 1 };
        int m_SelectionRows{ 1 };

        bool m_GridSnap;

    protected:
        std::shared_ptr<otterus_rendering::SpriteBatchRenderer> m_BatchRenderer;
        std::shared_ptr<struct Tile> m_MouseTile;

    protected:
        uint32_t CheckForTile(const glm::vec2& position);
        bool HasTileInRect(const glm::vec2& position, const glm::vec2& size) const;
        Tile BuildTileAtSelectionOffset(int colOffset, int rowOffset, const glm::vec2& worldPos) const;

        otterus_core::ECS::Entity CreateEntity();
        otterus_core::ECS::Entity CreateEntity(uint32_t id);

        void DrawMouseSprite();
        virtual void ExamineMousePosition() override;
    public:
        TileTool();
        virtual ~TileTool() = default;

        virtual void Create() = 0;
        virtual void Draw() = 0;
	    virtual void Update( Canvas& canvas ) override;

        void ClearMouseTextureData();
        void LoadSpriteTextureData(const std::string& textureName);
        const std::string& GetSpriteTexture() const;

        void SetSpriteSelection(int startX, int startY, int selectionCols = 1, int selectionRows = 1);
        void SetSpriteRect(const glm::vec2& spriteRect);

        inline int GetSelectionCols() const { return m_SelectionCols; }
        inline int GetSelectionRows() const { return m_SelectionRows; }

        const bool SpriteValid() const;

        inline void EnableGridSnap () {m_GridSnap = true; }
        inline void DisableGridSnap () {m_GridSnap = false;}
        const bool CanDrawOrCreate() const;

        inline Tile& GetTileData() { return *m_MouseTile; }
    };
}
