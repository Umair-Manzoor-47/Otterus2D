#include "RectToolCmds.h"
#include "Core/ECS/Registry.h"
#include "Core/ECS/Entity.h"
#include "Core/ECS/Components/AllComponents.h"

#include "Logger/Logger.h"
#include "editor/utilities/EditorUtilities.h"


using namespace otterus_core::ECS;

namespace otterus_editor
{
	void RectToolAddTilesCmd::undo()
	{
		OTTERUS_ASSERT( Registry && "The registry cannot be nullptr." );

		if ( !Registry )
		{
			OTTERUS_ERROR( "Failed to undo create tile. Registry was not set correctly." );
			return;
		}

		auto tileView = Registry->GetRegistry().view<TileComponent, TransformComponent>();
		for (const auto& tile : tiles)
		{
			const auto& tilePos = tile.transform.position;
			const auto layer = tile.sprite.layer;

			for (auto entity : tileView)
			{
				Entity checkedTile{ *Registry, entity };
				const auto& transform = checkedTile.GetComponent<TransformComponent>();
				const auto& sprite = checkedTile.GetComponent<SpriteComponent>();

				if ( tilePos.x >= transform.position.x &&
					 tilePos.x < transform.position.x + sprite.width * transform.scale.x &&
					 tilePos.y >= transform.position.y &&
					 tilePos.y < transform.position.y + sprite.height * transform.scale.y &&
					 layer == sprite.layer )
				{
					if (entity != entt::null)
					{
						Registry->GetRegistry().destroy( entity );
					}

					break;
				}
			}
		}
	}

	void RectToolAddTilesCmd::redo()
	{
		OTTERUS_ASSERT( Registry && "The registry cannot be nullptr." );

		if ( !Registry )
		{
			OTTERUS_ERROR( "Failed to redo create tile. Registry was not set correctly." );
			return;
		}

		for (const auto& tile : tiles)
		{
			CreateTileEntity(*Registry, tile);
		}
	}

	void RectToolRemoveTilesCmd::undo()
	{
		OTTERUS_ASSERT( Registry && "The registry cannot be nullptr." );

		if ( !Registry )
		{
			OTTERUS_ERROR( "Failed to undo remove tile. Registry was not set correctly." );
			return;
		}

		for (const auto& tile : tiles)
		{
			CreateTileEntity(*Registry, tile);
		}
	}

	void RectToolRemoveTilesCmd::redo()
	{
		OTTERUS_ASSERT( Registry && "The registry cannot be nullptr." );

		if ( !Registry )
		{
			OTTERUS_ERROR( "Failed to redo remove tile. Registry was not set correctly." );
			return;
		}

		auto tileView = Registry->GetRegistry().view<TileComponent, TransformComponent>();
		for (const auto& tile : tiles)
		{
			const auto& tilePos = tile.transform.position;
			const auto layer = tile.sprite.layer;

			for (auto entity : tileView)
			{
				Entity checkedTile{ *Registry, entity };
				const auto& transform = checkedTile.GetComponent<TransformComponent>();
				const auto& sprite = checkedTile.GetComponent<SpriteComponent>();

				if ( tilePos.x >= transform.position.x &&
					 tilePos.x < transform.position.x + sprite.width * transform.scale.x &&
					 tilePos.y >= transform.position.y &&
					 tilePos.y < transform.position.y + sprite.height * transform.scale.y &&
					 layer == sprite.layer )
				{
					if (entity != entt::null)
					{
						Registry->GetRegistry().destroy( entity );
					}

					break;
				}
			}
		}
	}
}