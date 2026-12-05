#pragma once

#include <string>
#include <string_view>

namespace otterus_utils
{
    std::string ToLower(std::string text);
    std::string ToUpper(std::string text);
    bool IsValidFilename(std::string_view name);
}
