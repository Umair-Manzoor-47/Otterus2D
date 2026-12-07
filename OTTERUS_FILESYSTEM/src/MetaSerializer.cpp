#include "OtterusFileSystem/Serializers/MetaSerializer.h"
#include "OtterusFileSystem/Serializers/JSONDeserializer.h"
#include "OtterusFileSystem/Serializers/JSONSerializer.h"

namespace otterus_filesystem
{
    bool MetaSerializer::Read(const std::string& metaPath, otterus_utils::AssetMeta& outMeta)
    {
        JSONDeserializer deserializer;
        if (!deserializer.LoadFromFile(metaPath, false))
            return false;

        const auto& doc = deserializer.GetDocument();

        if (!doc.HasMember("guid") || !doc["guid"].IsString())
            return false;
        outMeta.uid = otterus_utils::StringToUID(doc["guid"].GetString());
        if (outMeta.uid == otterus_utils::INVALID_UID)
            return false;

        if (!doc.HasMember("type") || !doc["type"].IsString())
            return false;
        if (!otterus_utils::StringToAssetType(doc["type"].GetString(), outMeta.type))
            return false;

        if (doc.HasMember("name") && doc["name"].IsString())
            outMeta.name = doc["name"].GetString();
        if (doc.HasMember("pixelArt") && doc["pixelArt"].IsBool())
            outMeta.pixelArt = doc["pixelArt"].GetBool();
        if (doc.HasMember("tileset") && doc["tileset"].IsBool())
            outMeta.tileset = doc["tileset"].GetBool();
        if (doc.HasMember("tileWidth") && doc["tileWidth"].IsInt())
            outMeta.tileWidth = doc["tileWidth"].GetInt();
        if (doc.HasMember("tileHeight") && doc["tileHeight"].IsInt())
            outMeta.tileHeight = doc["tileHeight"].GetInt();
        if (doc.HasMember("fontSize") && doc["fontSize"].IsNumber())
            outMeta.fontSize = static_cast<float>(doc["fontSize"].GetDouble());

        return true;
    }

    bool MetaSerializer::Write(const std::string& metaPath, const otterus_utils::AssetMeta& meta)
    {
        JSONSerializer serializer(metaPath);
        if (!serializer.StartDocument())
            return false;

        // Write UID as hex string so 64-bit precision is preserved in JSON
        serializer.AddKeyValuePair<std::string>("guid", otterus_utils::UIDToString(meta.uid));
        serializer.AddKeyValuePair<std::string>("type", otterus_utils::AssetTypeToString(meta.type));
        serializer.AddKeyValuePair<std::string>("name", meta.name);

        if (meta.type == otterus_utils::AssetType::TEXTURE)
        {
            serializer.AddKeyValuePair<bool>("pixelArt", meta.pixelArt);
            serializer.AddKeyValuePair<bool>("tileset", meta.tileset);
            if (meta.tileset)
            {
                serializer.AddKeyValuePair<int>("tileWidth", meta.tileWidth);
                serializer.AddKeyValuePair<int>("tileHeight", meta.tileHeight);
            }
        }
        else if (meta.type == otterus_utils::AssetType::FONT)
        {
            serializer.AddKeyValuePair<float>("fontSize", meta.fontSize);
        }

        return serializer.EndDocument();
    }
}
