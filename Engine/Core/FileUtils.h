#pragma once

#include <string>

namespace BigBox
{

    namespace FileUtils
    {
        bool LoadTextFile(const char* path, std::string& outText);
    }

} // namespace BigBox
