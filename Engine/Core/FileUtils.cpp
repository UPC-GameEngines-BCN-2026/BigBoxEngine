#include "Core/FileUtils.h"

#include <algorithm>
#include <cctype>

#include <SDL3/SDL.h>

namespace BigBox
{

    bool FileUtils::LoadTextFile(const char* path, std::string& outText)
    {
        size_t size = 0;
        void* data = SDL_LoadFile(path, &size);
        if (data == nullptr)
        {
            SDL_Log("No se pudo abrir '%s': %s", path, SDL_GetError());
            return false;
        }

        outText.assign(static_cast<const char*>(data), size);
        SDL_free(data);
        return true;
    }

    bool FileUtils::FileExists(const std::string& path)
    {
        SDL_PathInfo info;
        return SDL_GetPathInfo(path.c_str(), &info) && info.type == SDL_PATHTYPE_FILE;
    }

    bool FileUtils::SaveFile(const std::string& path, const std::string& data)
    {
        std::string directory = GetDirectory(path);
        if (directory != "")
        {
            directory.pop_back();
            if (directory != "")
                SDL_CreateDirectory(directory.c_str());
        }

        return SDL_SaveFile(path.c_str(), data.data(), data.size());
    }

    bool FileUtils::GetFileStamp(const std::string& path, long long& outTime, long long& outSize)
    {
        SDL_PathInfo info;
        if (!SDL_GetPathInfo(path.c_str(), &info))
            return false;

        outTime = info.modify_time;
        outSize = info.size;
        return true;
    }

    std::string FileUtils::MakeRelative(const std::string& path)
    {
        char* current = SDL_GetCurrentDirectory();
        if (current == nullptr)
            return path;
        std::string folder = current;
        SDL_free(current);

        std::string result = path;
        for (int i = 0; i < folder.size(); i++)
        {
            if (folder[i] == '\\')
                folder[i] = '/';
        }
        for (int i = 0; i < result.size(); i++)
        {
            if (result[i] == '\\')
                result[i] = '/';
        }

        if (result.size() > folder.size() && result.substr(0, folder.size()) == folder)
            return result.substr(folder.size());
        return path;
    }

    std::string FileUtils::GetExtension(const std::string& path)
    {
        const std::string fileName = GetFileName(path);
        const size_t dot = fileName.find_last_of('.');
        if (dot == std::string::npos)
            return "";

        std::string extension = fileName.substr(dot + 1);
        for (int i = 0; i < extension.size(); i++)
        {
            if (extension[i] >= 'A' && extension[i] <= 'Z')
                extension[i] = extension[i] + 32;
        }
        return extension;
    }

    std::string FileUtils::GetDirectory(const std::string& path)
    {
        const size_t separator = path.find_last_of("/\\");
        if (separator == std::string::npos)
            return "";
        return path.substr(0, separator + 1);
    }

    std::string FileUtils::GetFileName(const std::string& path)
    {
        const size_t separator = path.find_last_of("/\\");
        if (separator == std::string::npos)
            return path;
        return path.substr(separator + 1);
    }

    std::string FileUtils::GetFileNameWithoutExtension(const std::string& path)
    {
        const std::string fileName = GetFileName(path);
        const size_t dot = fileName.find_last_of('.');
        if (dot == std::string::npos)
            return fileName;
        return fileName.substr(0, dot);
    }

} // namespace BigBox
