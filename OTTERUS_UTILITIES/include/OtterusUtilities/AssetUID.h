#pragma once

#include <charconv>
#include <cstdint>
#include <random>
#include <string>
#include <string_view>

namespace otterus_utils
{
    using AssetUID = uint64_t;
    constexpr AssetUID INVALID_UID = 0;

    inline AssetUID GenerateUID()
    {
        static std::random_device device;
        static std::mt19937_64 engine((static_cast<uint64_t>(device()) << 32) | static_cast<uint64_t>(device()));

        AssetUID id = INVALID_UID;
        while (id == INVALID_UID)
            id = engine() & 0x7FFFFFFFFFFFFFFFULL;
        return id;
    }

    inline std::string UIDToString(AssetUID uid)
    {
        std::string result(16, '0');
        char buf[16]{};
        const auto [ptr, ec] = std::to_chars(buf, buf + sizeof(buf), uid, 16);
        if (ec == std::errc{})
        {
            const size_t len = static_cast<size_t>(ptr - buf);
            result.replace(16 - len, len, buf, len);
        }
        return result;
    }

    inline AssetUID StringToUID(std::string_view text)
    {
        if (text.size() != 16)
            return INVALID_UID;

        AssetUID value = INVALID_UID;
        const auto* begin = text.data();
        const auto* end = begin + text.size();
        const auto [ptr, ec] = std::from_chars(begin, end, value, 16);
        if (ec != std::errc{} || ptr != end)
            return INVALID_UID;

        return value;
    }
}
