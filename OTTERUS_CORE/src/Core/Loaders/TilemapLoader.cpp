#include "Core/Loaders/TilemapLoader.h"
#include "Core/ECS/Components/ComponentSerializer.h"
#include "Core/ECS/Registry.h"
#include "Core/ECS/Entity.h"
#include "OtterusFileSystem/Serializers/JSONDeserializer.h"
#include "OtterusFileSystem/Serializers/JSONSerializer.h"
#include "Logger/Logger.h"

using namespace otterus_filesystem;
using namespace otterus_core::ECS;

namespace otterus_core::Loaders
{
    bool TilemapLoader::SaveTilemapJSON(Registry& registry, const std::string& tilemapFile)
    {
        std::unique_ptr<JSONSerializer> serializer{ nullptr };

        try
        {
            serializer = std::make_unique<JSONSerializer>( tilemapFile );
        }
        catch ( const std::exception& ex )
        {
            OTTERUS_ERROR( "Failed to save tilemap [{}] - [{}]", tilemapFile, ex.what() );
            return false;
        }

        serializer->StartDocument();
        serializer->StartNewArray( "tilemap" );

        auto tiles = registry.GetRegistry().view<TileComponent>();

        for ( auto tile : tiles )
        {
            serializer->StartNewObject();
            serializer->StartNewObject( "components" );
            auto tileEnt{ Entity{ registry, tile } };

            ComponentSerializer::SerializeOptionalComponents( *serializer, tileEnt );

            serializer->EndObject(); // Components object
            serializer->EndObject(); // tile object
        }

        serializer->EndArray(); // Tilemap array
        return serializer->EndDocument();
    }

    bool TilemapLoader::LoadTilemapJSON(Registry& registry, const std::string& tilemapFile)
    {
        JSONDeserializer deserializer;
        if ( !deserializer.LoadFromFile( tilemapFile ) )
            return false;

        const auto& doc = deserializer.GetDocument();
        if ( !doc.HasMember( "tilemap" ) || !doc[ "tilemap" ].IsArray() )
        {
            OTTERUS_ERROR( "Failed to load tilemap: File: [{}] - Missing 'tilemap' array.", tilemapFile );
            return false;
        }

        const rapidjson::Value& tilemap = doc[ "tilemap" ];
        if ( tilemap.Size() < 1 )
        {
            OTTERUS_ERROR( "Failed to load tilemap: File: [{}] - There needs to be at least 1 tile.", tilemapFile );
            return false;
        }

        for ( const auto& tile : tilemap.GetArray() )
        {
            Entity newTile{ registry, "", "" };
            const auto& components = tile[ "components" ];

            ComponentSerializer::DeserializeOptionalComponents( components, newTile );

            if ( !newTile.HasComponent<TileComponent>() )
                newTile.AddComponent<TileComponent>( static_cast<uint32_t>( newTile.GetEntity() ) );
            else
                newTile.GetComponent<TileComponent>().id = static_cast<uint32_t>( newTile.GetEntity() );
        }

        return true;
    }

    bool TilemapLoader::SaveTilemap(Registry& registry, const std::string& tilemapFile, bool useJSON)
    {
        if (useJSON)
            return SaveTilemapJSON(registry, tilemapFile);
        return false;
    }

    bool TilemapLoader::LoadTilemap(Registry& registry, const std::string& tilemapFile, bool useJSON)
    {
        if (useJSON)
            return LoadTilemapJSON(registry, tilemapFile);
        return false;
    }
}
