#include "Core/Resources/AssetDatabase.h"
#include "Core/Resources/AssetManager.h"
#include "OtterusFileSystem/Serializers/MetaSerializer.h"
#include "OtterusFileSystem/Utilities/PathUtilities.h"
#include "OtterusUtilities/StringUtilities.h"
#include <Logger/Logger.h>
#include <filesystem>

namespace otterus_resources
{
    std::string AssetDatabase::MakeKey(otterus_utils::AssetType type, const std::string& name) const
    {
        return otterus_utils::AssetTypeToString(type) + ":" + name;
    }

    void AssetDatabase::Scan(const std::string& rootPath)
    {
        m_RootPath = otterus_filesystem::NormalizePath(rootPath);
        m_Records.clear();
        m_NameToUID.clear();

        std::error_code ec;
        std::filesystem::recursive_directory_iterator it(rootPath, ec);
        if (ec)
        {
            OTTERUS_ERROR("[AssetDatabase] Failed to scan '{}': {}", rootPath, ec.message());
            return;
        }

        for (const auto& entry : it)
        {
            if (entry.is_regular_file())
                Register(entry.path().generic_string());
        }
    }

    std::optional<AssetRecord> AssetDatabase::Register(const std::string& path)
    {
        const std::filesystem::path fsPath(path);
        if (otterus_utils::ToLower(fsPath.extension().generic_string()) == ".romp")
            return std::nullopt;

        otterus_utils::AssetType type = otterus_utils::AssetType::NO_TYPE;
        if (!otterus_utils::AssetTypeFromPath(fsPath, type))
            return std::nullopt;

        if (auto existing = FindByPath(path))
            return existing;

        const std::string metaPath = path + ".romp";
        otterus_utils::AssetMeta meta;
        bool needsWrite = false;

        if (!otterus_filesystem::MetaSerializer::Read(metaPath, meta))
        {
            meta = otterus_utils::AssetMeta{};
            meta.uid = otterus_utils::GenerateUID();
            meta.type = type;
            needsWrite = true;
        }

        while (m_Records.contains(meta.uid))
        {
            OTTERUS_LOG("[AssetDatabase] Duplicate UID for '{}', generating new UID.", path);
            meta.uid = otterus_utils::GenerateUID();
            needsWrite = true;
        }

        if (meta.name.empty())
        {
            meta.name = fsPath.stem().generic_string();
            needsWrite = true;
        }

        if (m_NameToUID.contains(MakeKey(meta.type, meta.name)))
        {
            const std::string originalName = meta.name;
            meta.name = meta.name + "_" + otterus_utils::UIDToString(meta.uid).substr(0, 4);
            OTTERUS_LOG("[AssetDatabase] Name '{}' already used, renamed '{}' -> '{}'.", originalName, path, meta.name);
            needsWrite = true;
        }

        if (needsWrite && !otterus_filesystem::MetaSerializer::Write(metaPath, meta))
        {
            OTTERUS_ERROR("[AssetDatabase] Failed to write metadata file '{}'.", metaPath);
        }

        AssetRecord record{ meta, path };
        m_Records.emplace(meta.uid, record);
        m_NameToUID.emplace(MakeKey(meta.type, meta.name), meta.uid);
        return record;
    }

    bool AssetDatabase::IsUnderRoot(const std::string& path) const
    {
        if (m_RootPath.empty())
            return false;

        const std::string normPath = otterus_filesystem::NormalizePath(path);
        if (normPath.size() <= m_RootPath.size())
            return false;

        return normPath.compare(0, m_RootPath.size(), m_RootPath) == 0 &&
               normPath[m_RootPath.size()] == '/';
    }

    int AssetDatabase::ImportAll(AssetManager& manager) const
    {
        int loadedCount = 0;

        for (const auto& [uid, record] : m_Records)
        {
            const otterus_utils::AssetMeta& meta = record.meta;
            const std::string& path = record.path;

            if (manager.HasAsset(meta.name, meta.type) && !manager.DeleteAsset(meta.name, meta.type))
                continue;

            bool ok = false;
            switch (meta.type)
            {
                case otterus_utils::AssetType::TEXTURE:
                    ok = manager.AddTexture(meta.name, path, meta.pixelArt, meta.tileset);
                    break;
                case otterus_utils::AssetType::FONT:
                    ok = manager.AddFont(meta.name, path, meta.fontSize);
                    break;
                case otterus_utils::AssetType::MUSIC:
                    ok = manager.AddMusic(meta.name, path);
                    break;
                case otterus_utils::AssetType::SOUNDFX:
                    ok = manager.AddSoundFX(meta.name, path);
                    break;
                default:
                    break;
            }

            if (ok)
                ++loadedCount;
        }

        return loadedCount;
    }

    std::optional<AssetRecord> AssetDatabase::FindByUID(otterus_utils::AssetUID uid) const
    {
        auto it = m_Records.find(uid);
        if (it == m_Records.end())
            return std::nullopt;
        return it->second;
    }

    std::optional<AssetRecord> AssetDatabase::FindByName(otterus_utils::AssetType type, const std::string& name) const
    {
        auto it = m_NameToUID.find(MakeKey(type, name));
        if (it == m_NameToUID.end())
            return std::nullopt;
        return FindByUID(it->second);
    }

    std::optional<AssetRecord> AssetDatabase::FindByPath(const std::string& path) const
    {
        const std::string normPath = otterus_filesystem::NormalizePath(path);
        if (normPath.empty())
            return std::nullopt;

        for (const auto& [uid, record] : m_Records)
        {
            if (otterus_filesystem::NormalizePath(record.path) == normPath)
                return record;
        }
        return std::nullopt;
    }

    std::vector<AssetRecord> AssetDatabase::GetRecordsByType(otterus_utils::AssetType type) const
    {
        std::vector<AssetRecord> records;
        for (const auto& [uid, record] : m_Records)
        {
            if (record.meta.type == type)
                records.push_back(record);
        }
        return records;
    }

    bool AssetDatabase::UpdateMeta(otterus_utils::AssetUID uid, const otterus_utils::AssetMeta& updatedMeta)
    {
        auto it = m_Records.find(uid);
        if (it == m_Records.end())
            return false;

        AssetRecord& record = it->second;
        record.meta.pixelArt = updatedMeta.pixelArt;
        record.meta.tileset = updatedMeta.tileset;
        record.meta.tileWidth = updatedMeta.tileWidth;
        record.meta.tileHeight = updatedMeta.tileHeight;
        record.meta.fontSize = updatedMeta.fontSize;

        const std::string metaPath = record.path + ".romp";
        if (!otterus_filesystem::MetaSerializer::Write(metaPath, record.meta))
        {
            OTTERUS_ERROR("[AssetDatabase] Failed to write updated metadata file '{}'.", metaPath);
            return false;
        }

        return true;
    }

    bool AssetDatabase::Rename(otterus_utils::AssetUID uid, const std::string& newName)
    {
        auto it = m_Records.find(uid);
        if (it == m_Records.end() || newName.empty())
            return false;

        AssetRecord& record = it->second;
        if (record.meta.name == newName)
            return true;

        if (m_NameToUID.contains(MakeKey(record.meta.type, newName)))
        {
            OTTERUS_ERROR("[AssetDatabase] Cannot rename '{}' to '{}': name already exists.", record.meta.name, newName);
            return false;
        }

        const std::filesystem::path oldPath(record.path);
        const std::filesystem::path newPath = oldPath.parent_path() / (newName + oldPath.extension().string());
        const std::filesystem::path oldMetaPath(record.path + ".romp");
        const std::filesystem::path newMetaPath(newPath.generic_string() + ".romp");

        std::error_code ec;
        if (oldPath != newPath)
        {
            if (std::filesystem::exists(newPath, ec) || std::filesystem::exists(newMetaPath, ec))
            {
                OTTERUS_ERROR("[AssetDatabase] Target path '{}' already exists on disk.", newPath.generic_string());
                return false;
            }

            std::filesystem::rename(oldPath, newPath, ec);
            if (ec)
            {
                OTTERUS_ERROR("[AssetDatabase] Failed to rename '{}' -> '{}': {}", oldPath.generic_string(), newPath.generic_string(), ec.message());
                return false;
            }

            if (std::filesystem::exists(oldMetaPath, ec))
            {
                std::filesystem::rename(oldMetaPath, newMetaPath, ec);
                if (ec)
                {
                    std::error_code rollbackEc;
                    std::filesystem::rename(newPath, oldPath, rollbackEc);
                    OTTERUS_ERROR("[AssetDatabase] Failed to rename meta '{}' -> '{}': {}", oldMetaPath.generic_string(), newMetaPath.generic_string(), ec.message());
                    return false;
                }
            }
        }

        m_NameToUID.erase(MakeKey(record.meta.type, record.meta.name));
        record.meta.name = newName;
        record.path = newPath.generic_string();
        m_NameToUID.emplace(MakeKey(record.meta.type, newName), uid);

        return otterus_filesystem::MetaSerializer::Write(newMetaPath.generic_string(), record.meta);
    }

    bool AssetDatabase::Remove(otterus_utils::AssetUID uid)
    {
        auto it = m_Records.find(uid);
        if (it == m_Records.end())
            return false;

        m_NameToUID.erase(MakeKey(it->second.meta.type, it->second.meta.name));
        m_Records.erase(it);
        return true;
    }
}
