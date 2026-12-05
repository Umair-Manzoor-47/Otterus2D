#pragma once

#include <map>
#include <optional>
#include <string>
#include "OtterusUtilities/AssetMeta.h"

namespace otterus_resources
{
    class AssetManager;

    struct AssetRecord
    {
        otterus_utils::AssetMeta meta;
        std::string path;
    };

    class AssetDatabase
    {
    private:
        std::map<otterus_utils::AssetUID, AssetRecord> m_Records;
        std::map<std::string, otterus_utils::AssetUID> m_NameToUID;

        std::string MakeKey(otterus_utils::AssetType type, const std::string& name) const;
        void Register(const std::string& path);

    public:
        void Scan(const std::string& rootPath);
        int ImportAll(AssetManager& manager) const;

        [[nodiscard]] std::optional<AssetRecord> FindByUID(otterus_utils::AssetUID uid) const;
        [[nodiscard]] std::optional<AssetRecord> FindByName(otterus_utils::AssetType type, const std::string& name) const;
        [[nodiscard]] const std::map<otterus_utils::AssetUID, AssetRecord>& GetAll() const { return m_Records; }

        bool Rename(otterus_utils::AssetUID uid, const std::string& newName);
    };
}
