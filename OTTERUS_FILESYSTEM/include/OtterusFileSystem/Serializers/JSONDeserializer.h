#pragma once

#include <string>
#include <rapidjson/document.h>

namespace otterus_filesystem
{
    class JSONDeserializer
    {
    private:
        rapidjson::Document m_Document;
        bool m_Valid{ false };

    public:
        JSONDeserializer() = default;
        explicit JSONDeserializer(const std::string& filename);
        ~JSONDeserializer() = default;

        bool LoadFromFile(const std::string& filename, bool logOpenError = true);
        inline bool IsValid() const { return m_Valid; }
        inline const rapidjson::Document& GetDocument() const { return m_Document; }
    };
}
