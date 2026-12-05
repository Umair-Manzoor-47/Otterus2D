#pragma once

#include <string>
#include "OtterusUtilities/AssetMeta.h"

namespace otterus_filesystem
{
    class MetaSerializer
    {
    public:
        MetaSerializer() = delete;

        static bool Read(const std::string& metaPath, otterus_utils::AssetMeta& outMeta);
        static bool Write(const std::string& metaPath, const otterus_utils::AssetMeta& meta);
    };
}
