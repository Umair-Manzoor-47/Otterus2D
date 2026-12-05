#include "Core/Loaders/SceneLoader.h"

#include "Core/ECS/Components/ComponentSerializer.h"
#include "Core/ECS/Registry.h"
#include "Core/ECS/Entity.h"
#include "OtterusFileSystem/Serializers/JSONSerializer.h"
#include "Logger/Logger.h"
#include <rapidjson/error/en.h>
#include <filesystem>

using namespace otterus_filesystem;
using namespace otterus_core::ECS;

namespace fs = std::filesystem;


namespace otterus_core::Loaders {

    bool SceneLoader::SaveSceneJSON(Registry &registry, const std::string &sceneFilePath) {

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

        fs::path scenePath{ sceneFilePath };
        if ( !fs::exists( scenePath ) )
        {
            OTTERUS_ERROR( "Failed to save scene - Filepath does not exist [{}]", sceneFilePath );
            return false;
        }

        serializer->StartDocument();
        serializer->StartNewArray( "scene" );

        auto entities = registry.GetRegistry().view<entt::entity>(
                                                entt::exclude<ScriptComponent, TileComponent>);

        for ( auto entity : entities )
        {
            serializer->StartNewObject();
            serializer->StartNewObject( "components" );
            auto ent{ Entity{ registry, entity } };

            const auto& identity = ent.GetComponent<Identification>();
            SERIALIZE_COMPONENT( *serializer, identity );

            if ( ent.HasComponent<TransformComponent>() ) {
                const auto& transform = ent.GetComponent<TransformComponent>();
                SERIALIZE_COMPONENT( *serializer, transform );
            }

            if ( ent.HasComponent<SpriteComponent>() ) {
                const auto& sprite = ent.GetComponent<SpriteComponent>();
                SERIALIZE_COMPONENT( *serializer, sprite );
            }

            if ( ent.HasComponent<BoxColliderComponent>() )
            {
                const auto& boxCollider = ent.GetComponent<BoxColliderComponent>();
                SERIALIZE_COMPONENT( *serializer, boxCollider );
            }

            if ( ent.HasComponent<CircleColliderComponent>() )
            {
                const auto& circleCollider = ent.GetComponent<CircleColliderComponent>();
                SERIALIZE_COMPONENT( *serializer, circleCollider );
            }

            if ( ent.HasComponent<AnimationComponent>() )
            {
                const auto& animation = ent.GetComponent<AnimationComponent>();
                SERIALIZE_COMPONENT( *serializer, animation );
            }

            if ( ent.HasComponent<PhysicsComponent>() )
            {
                const auto& physics = ent.GetComponent<PhysicsComponent>();
                SERIALIZE_COMPONENT( *serializer, physics );
            }

            serializer->EndObject(); // Components object
            serializer->EndObject(); // tile object
        }

        serializer->EndArray(); // scene array
        return serializer->EndDocument();
    }

    bool SceneLoader::LoadSceneJSON(Registry &registry, const std::string &sceneFilePath) {

    	std::ifstream sceneFile;
		sceneFile.open( sceneFilePath );

		if ( !sceneFile.is_open() )
		{
			OTTERUS_ERROR( "Failed to open scene file [{}]", sceneFilePath );
			return false;
		}

		std::stringstream ss;
		ss << sceneFile.rdbuf();
		std::string contents = ss.str();
		rapidjson::StringStream jsonStr{ contents.c_str() };

		rapidjson::Document doc;
		doc.ParseStream( jsonStr );

		if ( doc.HasParseError() || !doc.IsObject() )
		{
			OTTERUS_ERROR( "Failed to load Scene File: [{}] is not valid JSON. - {} - {}",
						 sceneFilePath,
						 rapidjson::GetParseError_En( doc.GetParseError() ),
						 doc.GetErrorOffset() );
			return false;
		}

		const rapidjson::Value& scene = doc[ "scene" ];
		if (!scene.IsArray() || scene.Size() < 1)
		{
			OTTERUS_LOG( "Scene File at path [{}] is empty.", sceneFilePath );
			return true;
		}

		for (const auto& entity : scene.GetArray())
		{
			Entity newEntity{ registry, "", "" };
			const auto& components = entity[ "components" ];

			// Identification
			const auto& jsonIdentity = components[ "identification" ];
			auto& identity = newEntity.AddComponent<Identification>();
			DESERIALIZE_COMPONENT( jsonIdentity, identity );

			// Transform
			if (components.HasMember("transform")) {
				const auto& jsonTransform = components[ "transform" ];
				auto& transform = newEntity.AddComponent<TransformComponent>();
				DESERIALIZE_COMPONENT( jsonTransform, transform );
			}

			// Sprite
			if (components.HasMember("sprite")) {
				const auto& jsonSprite = components[ "sprite" ];
				auto& sprite = newEntity.AddComponent<SpriteComponent>();
				DESERIALIZE_COMPONENT( jsonSprite, sprite);
			}

			if (components.HasMember("boxCollider"))
			{
				const auto& jsonBoxCollider = components[ "boxCollider" ];
				auto& boxCollider = newEntity.AddComponent<BoxColliderComponent>();
				DESERIALIZE_COMPONENT( jsonBoxCollider, boxCollider );
			}

			if ( components.HasMember( "circleCollider" ) )
			{
				const auto& jsonCircleCollider = components[ "circleCollider" ];
				auto& circleCollider = newEntity.AddComponent<CircleColliderComponent>();
				DESERIALIZE_COMPONENT( jsonCircleCollider, circleCollider );
			}

			if ( components.HasMember( "animation" ) )
			{
				const auto& jsonAnimation = components[ "animation" ];
				auto& animation = newEntity.AddComponent<AnimationComponent>();
				DESERIALIZE_COMPONENT( jsonAnimation, animation );
			}

			if ( components.HasMember( "physics" ) )
			{
				const auto& jsonPhysics = components[ "physics" ];
				auto& physics = newEntity.AddComponent<PhysicsComponent>();
				DESERIALIZE_COMPONENT( jsonPhysics, physics );
			}
		}

		sceneFile.close();
		return true;

    }

    bool SceneLoader::SaveScene(Registry &registry, const std::string &sceneFilePath, bool useJSON) {
        if (useJSON)
            return SaveSceneJSON(registry, sceneFilePath);
        return false;
    }

    bool SceneLoader::LoadScene(Registry &registry, const std::string &sceneFilePath, bool useJSON) {
        if (useJSON)
            return LoadSceneJSON(registry, sceneFilePath);
        return false;
    }
}
