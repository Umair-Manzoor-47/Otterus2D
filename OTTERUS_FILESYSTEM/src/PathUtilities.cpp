#include "OtterusFileSystem/Utilities/PathUtilities.h"
#include <filesystem>

namespace otterus_filesystem
{
    std::string NormalizePath(const std::string& path)
    {
        if (path.empty())
            return {};

        std::error_code ec;
        const std::filesystem::path canonical = std::filesystem::weakly_canonical(path, ec);
        if (!ec)
            return canonical.generic_string();

        return std::filesystem::path(path).lexically_normal().generic_string();
    }
}
