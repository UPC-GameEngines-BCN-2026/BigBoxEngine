#pragma once

#include <filesystem>
#include <string>

namespace BigBox
{

    namespace FileUtils
    {
        // Folder that contains Assets/ and Library/, resolved at runtime:
        // exe folder -> current directory -> source folder (dev builds only).
        const std::filesystem::path& GetProjectRoot();

        bool LoadTextFile(const char* path, std::string& outText);

        bool FileExists(const std::string& path);

        bool SaveFile(const std::string& path, const std::string& data);

        bool GetFileStamp(const std::string& path, long long& outTime, long long& outSize);

        std::string MakeRelative(const std::string& path);

        std::string GetExtension(const std::string& path);

        std::string GetDirectory(const std::string& path);

        std::string GetFileName(const std::string& path);

        std::string GetFileNameWithoutExtension(const std::string& path);
    }

} // namespace BigBox
