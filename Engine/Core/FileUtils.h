#pragma once

#include <string>

namespace BigBox
{

    namespace FileUtils
    {
        bool LoadTextFile(const char* path, std::string& outText);

        bool FileExists(const std::string& path);

        std::string GetExtension(const std::string& path);

        std::string GetDirectory(const std::string& path);

        std::string GetFileName(const std::string& path);

        std::string GetFileNameWithoutExtension(const std::string& path);
    }

} // namespace BigBox
