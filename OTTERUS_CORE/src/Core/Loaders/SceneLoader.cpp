#include "Core/Loaders/SceneLoader.h"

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
    bool SceneLoader::SaveScene( Registry& registry, const std::string& sceneFilePath, const SceneData& sceneData )
    {
        std::unique_ptr<JSONSerializer> serializer{ nullptr };
        try
        {
            serializer = std::make_unique<JSONSerializer>( sceneFilePath );
        }
        catch ( const std::exception& ex )
        {
            OTTERUS_ERROR( "Failed to save scene [{}] - [{}]", sceneFilePath, ex.what() );
            return false;
        }

        serializer->StartDocument();

        serializer->StartNewObject( "sceneData" )
            .StartNewObject( "canvas" )
            .AddKeyValuePair( "width", sceneData.canvas.width )
            .AddKeyValuePair( "height", sceneData.canvas.height )
            .AddKeyValuePair( "tileWidth", sceneData.canvas.tileWidth )
            .AddKeyValuePair( "tileHeight", sceneData.canvas.tileHeight )
            .EndObject()
            .StartNewObject( "lighting" )
            .AddKeyValuePair( "enabled", sceneData.lighting.enabled )
            .StartNewObject( "ambientColor" )
            .AddKeyValuePair( "r", static_cast<int>( sceneData.lighting.ambientColor.r ) )
            .AddKeyValuePair( "g", static_cast<int>( sceneData.lighting.ambientColor.g ) )
            .AddKeyValuePair( "b", static_cast<int>( sceneData.lighting.ambientColor.b ) )
            .AddKeyValuePair( "a", static_cast<int>( sceneData.lighting.ambientColor.a ) )
            .EndObject()
            .EndObject()
            .StartNewArray( "layers" );

        for ( const auto& layer : sceneData.layerParams )
        {
            serializer->StartNewObject()
                .AddKeyValuePair( "layerName", layer.layerName )
                .AddKeyValuePair( "visible", layer.visible )
                .EndObject();
        }

        serializer->EndArray();  // layers
        serializer->EndObject(); // sceneData

        serializer->StartNewArray( "entities" );

        auto entities = registry.GetRegistry().view<entt::entity>( entt::exclude<ScriptComponent> );
        for ( auto entity : entities )
        {
            serializer->StartNewObject();
            serializer->StartNewObject( "components" );
            Entity ent{ registry, entity };

            const Identification identity = ent.HasComponent<Identification>()
                ? ent.GetComponent<Identification>()
                : Identification{ .name = "", .group = "", .entity_id = static_cast<int32_t>( entity ) };
            SERIALIZE_COMPONENT( *serializer, identity );

            ComponentSerializer::SerializeOptionalComponents( *serializer, ent );

            serializer->EndObject(); // components
            serializer->EndObject(); // entity
        }

        serializer->EndArray(); // entities
        return serializer->EndDocument();
    }

    bool SceneLoader::LoadScene( Registry& registry, const std::string& sceneFilePath, SceneData& outSceneData )
    {
        JSONDeserializer deserializer;
        if ( !deserializer.LoadFromFile( sceneFilePath ) )
            return false;

        const auto& doc = deserializer.GetDocument();
        if ( !doc.HasMember( "sceneData" ) || !doc[ "sceneData" ].IsObject() ||
             !doc.HasMember( "entities" ) || !doc[ "entities" ].IsArray() )
        {
            OTTERUS_ERROR( "Failed to load Scene File: [{}] is missing required 'sceneData' or 'entities' block.", sceneFilePath );
            return false;
        }

        const auto& dataObj = doc[ "sceneData" ];
        if ( !dataObj.HasMember( "canvas" ) || !dataObj[ "canvas" ].IsObject() ||
             !dataObj.HasMember( "lighting" ) || !dataObj[ "lighting" ].IsObject() ||
             !dataObj.HasMember( "layers" ) || !dataObj[ "layers" ].IsArray() )
        {
            OTTERUS_ERROR( "Failed to load Scene File: [{}] has invalid 'sceneData' schema.", sceneFilePath );
            return false;
        }

        outSceneData = SceneData{};

        const auto& canvas = dataObj[ "canvas" ];
        outSceneData.canvas.width = canvas[ "width" ].GetInt();
        outSceneData.canvas.height = canvas[ "height" ].GetInt();
        outSceneData.canvas.tileWidth = canvas[ "tileWidth" ].GetInt();
        outSceneData.canvas.tileHeight = canvas[ "tileHeight" ].GetInt();

        const auto& lighting = dataObj[ "lighting" ];
        outSceneData.lighting.enabled = lighting[ "enabled" ].GetBool();
        const auto& color = lighting[ "ambientColor" ];
        outSceneData.lighting.ambientColor.r = static_cast<GLubyte>( color[ "r" ].GetInt() );
        outSceneData.lighting.ambientColor.g = static_cast<GLubyte>( color[ "g" ].GetInt() );
        outSceneData.lighting.ambientColor.b = static_cast<GLubyte>( color[ "b" ].GetInt() );
        outSceneData.lighting.ambientColor.a = static_cast<GLubyte>( color[ "a" ].GetInt() );

        for ( const auto& layerVal : dataObj[ "layers" ].GetArray() )
        {
            otterus_utils::SpriteLayerParams layer{};
            layer.layerName = layerVal[ "layerName" ].GetString();
            layer.visible = layerVal[ "visible" ].GetBool();
            outSceneData.layerParams.emplace_back( std::move( layer ) );
        }

        const rapidjson::Value& entities = doc[ "entities" ];
        for ( const auto& entityVal : entities.GetArray() )
        {
            const auto& components = entityVal[ "components" ];

            Identification id{};
            DESERIALIZE_COMPONENT( components[ "identification" ], id );
            Entity newEntity{ registry, id.name, id.group };

            ComponentSerializer::DeserializeOptionalComponents( components, newEntity );

            if ( newEntity.HasComponent<TileComponent>() )
                newEntity.GetComponent<TileComponent>().id = static_cast<uint32_t>( newEntity.GetEntity() );
        }

        return true;
    }
}
