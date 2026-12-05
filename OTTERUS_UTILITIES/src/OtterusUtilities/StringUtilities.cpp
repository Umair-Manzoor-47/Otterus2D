#include "OtterusUtilities/StringUtilities.h"
#include <algorithm>
#include <cctype>

namespace otterus_utils
{
    std::string ToLower(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return text;
    }

    std::string ToUpper(std::string text)
    {
        std::transform(text.begin(), text.end(), text.begin(),
            [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
        return text;
    }

    bool IsValidFilename(std::string_view name)
    {
        if (name.empty() || name == "." || name == "..")
            return false;

        constexpr std::string_view kInvalidChars = "/\\:*?\"<>|";
        return name.find_first_of(kInvalidChars) == std::string_view::npos;
    }
}
