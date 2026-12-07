#pragma once

#include <map>
#include <optional>
#include <string>
#include <vector>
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
        std::string m_RootPath;
        std::map<otterus_utils::AssetUID, AssetRecord> m_Records;
        std::map<std::string, otterus_utils::AssetUID> m_NameToUID;

        std::string MakeKey(otterus_utils::AssetType type, const std::string& name) const;

    public:
        void Scan(const std::string& rootPath);
        int ImportAll(AssetManager& manager) const;

        std::optional<AssetRecord> Register(const std::string& path);
        bool IsUnderRoot(const std::string& path) const;
        [[nodiscard]] const std::string& GetRootPath() const { return m_RootPath; }

        [[nodiscard]] std::optional<AssetRecord> FindByUID(otterus_utils::AssetUID uid) const;
        [[nodiscard]] std::optional<AssetRecord> FindByName(otterus_utils::AssetType type, const std::string& name) const;
        [[nodiscard]] std::optional<AssetRecord> FindByPath(const std::string& path) const;
        [[nodiscard]] std::vector<AssetRecord> GetRecordsByType(otterus_utils::AssetType type) const;
        [[nodiscard]] const std::map<otterus_utils::AssetUID, AssetRecord>& GetAll() const { return m_Records; }

        bool UpdateMeta(otterus_utils::AssetUID uid, const otterus_utils::AssetMeta& updatedMeta);
        bool Rename(otterus_utils::AssetUID uid, const std::string& newName);
        bool Remove(otterus_utils::AssetUID uid);
    };
}
