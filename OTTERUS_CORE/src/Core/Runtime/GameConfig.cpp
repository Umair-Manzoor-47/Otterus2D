#include "Core/Runtime/GameConfig.h"

#include <Logger/Logger.h>
#include <OtterusFileSystem/Serializers/JSONDeserializer.h>
#include <OtterusFileSystem/Serializers/JSONSerializer.h>

#include <algorithm>
#include <memory>

using namespace otterus_filesystem;

namespace otterus_core
{
    bool GameConfigSerializer::Save( const std::string& filePath, const GameConfig& config )
    {
        std::unique_ptr<JSONSerializer> serializer{ nullptr };
        try
        {
            serializer = std::make_unique<JSONSerializer>( filePath );
        }
        catch ( const std::exception& ex )
        {
            OTTERUS_ERROR( "Failed to save game config [{}] - [{}]", filePath, ex.what() );
            return false;
        }

        serializer->StartDocument();
        serializer->AddKeyValuePair( "title", config.title )
            .AddKeyValuePair( "startScene", config.startScene )
            .AddKeyValuePair( "entryScript", config.entryScript )
            .AddKeyValuePair( "assetsRoot", config.assetsRoot )
            .StartNewObject( "window" )
            .AddKeyValuePair( "width", config.windowWidth )
            .AddKeyValuePair( "height", config.windowHeight )
            .AddKeyValuePair( "fullscreen", config.fullscreen )
            .AddKeyValuePair( "resizable", config.resizable )
            .AddKeyValuePair( "vsync", config.vsync )
            .EndObject();

        return serializer->EndDocument();
    }

    bool GameConfigSerializer::Load( const std::string& filePath, GameConfig& outConfig )
    {
        JSONDeserializer deserializer;
        if ( !deserializer.LoadFromFile( filePath ) )
        {
            OTTERUS_ERROR( "Failed to load game config [{}].", filePath );
            return false;
        }

        const auto& doc = deserializer.GetDocument();
        if ( !doc.IsObject() )
        {
            OTTERUS_ERROR( "Invalid game config [{}]: root is not a JSON object.", filePath );
            return false;
        }

        GameConfig loaded{};

        if ( doc.HasMember( "title" ) && doc[ "title" ].IsString() )
            loaded.title = doc[ "title" ].GetString();

        if ( doc.HasMember( "startScene" ) && doc[ "startScene" ].IsString() )
            loaded.startScene = doc[ "startScene" ].GetString();

        if ( doc.HasMember( "entryScript" ) && doc[ "entryScript" ].IsString() )
            loaded.entryScript = doc[ "entryScript" ].GetString();

        if ( doc.HasMember( "assetsRoot" ) && doc[ "assetsRoot" ].IsString() )
            loaded.assetsRoot = doc[ "assetsRoot" ].GetString();

        if ( doc.HasMember( "window" ) && doc[ "window" ].IsObject() )
        {
            const auto& win = doc[ "window" ];
            if ( win.HasMember( "width" ) && win[ "width" ].IsInt() )
                loaded.windowWidth = std::max( GameConfig::MIN_WINDOW_WIDTH, win[ "width" ].GetInt() );
            if ( win.HasMember( "height" ) && win[ "height" ].IsInt() )
                loaded.windowHeight = std::max( GameConfig::MIN_WINDOW_HEIGHT, win[ "height" ].GetInt() );
            if ( win.HasMember( "fullscreen" ) && win[ "fullscreen" ].IsBool() )
                loaded.fullscreen = win[ "fullscreen" ].GetBool();
            if ( win.HasMember( "resizable" ) && win[ "resizable" ].IsBool() )
                loaded.resizable = win[ "resizable" ].GetBool();
            if ( win.HasMember( "vsync" ) && win[ "vsync" ].IsBool() )
                loaded.vsync = win[ "vsync" ].GetBool();
        }

        if ( loaded.startScene.empty() || loaded.entryScript.empty() )
        {
            OTTERUS_ERROR( "Invalid game config [{}]: 'startScene' and 'entryScript' are required.", filePath );
            return false;
        }

        outConfig = std::move( loaded );
        return true;
    }
}
