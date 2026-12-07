#include "OtterusFileSystem/Serializers/JSONDeserializer.h"
#include "Logger.h"
#include <rapidjson/error/en.h>
#include <fstream>
#include <sstream>

namespace otterus_filesystem
{
    JSONDeserializer::JSONDeserializer(const std::string& filename)
    {
        LoadFromFile(filename);
    }

    bool JSONDeserializer::LoadFromFile(const std::string& filename, bool logOpenError)
    {
        m_Valid = false;
        m_Document.SetNull();

        std::ifstream file{ filename };
        if (!file.is_open())
        {
            if (logOpenError)
                OTTERUS_ERROR("Failed to open JSON file [{}]", filename);
            return false;
        }

        std::stringstream ss;
        ss << file.rdbuf();
        const std::string contents = ss.str();
        file.close();

        rapidjson::StringStream jsonStr{ contents.c_str() };
        m_Document.ParseStream(jsonStr);

        if (m_Document.HasParseError() || !m_Document.IsObject())
        {
            OTTERUS_ERROR("Failed to parse JSON file [{}]: {} (offset {})",
                filename,
                rapidjson::GetParseError_En(m_Document.GetParseError()),
                m_Document.GetErrorOffset());
            return false;
        }

        m_Valid = true;
        return true;
    }
}
