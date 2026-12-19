#pragma once

#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <SDL3/SDL.h>

#include "Core/FileUtils.h"

namespace BigBox
{

    namespace JsonUtils
    {
        inline bool LoadJsonFile(const char* path, nlohmann::json& out)
        {
            std::string text;
            if (!FileUtils::LoadTextFile(path, text))
                return false;

            out = nlohmann::json::parse(text, nullptr, /*allow_exceptions = */ false);
            if (out.is_discarded())
            {
                SDL_Log("JSON invalido en '%s'", path);
                return false;
            }
            return true;
        }

        inline std::string ToText(const nlohmann::json& j)
        {
            return j.dump(4, ' ', false, nlohmann::json::error_handler_t::replace);
        }

        inline std::string GetString(const nlohmann::json& j, const char* key,
                                     const std::string& fallback = "")
        {
            auto it = j.find(key);
            if (it != j.end() && it->is_string())
                return it->get<std::string>();
            return fallback;
        }

        inline bool GetBool(const nlohmann::json& j, const char* key, bool fallback = false)
        {
            auto it = j.find(key);
            if (it != j.end() && it->is_boolean())
                return it->get<bool>();
            return fallback;
        }

        inline int GetInt(const nlohmann::json& j, const char* key, int fallback = 0)
        {
            auto it = j.find(key);
            if (it != j.end() && it->is_number_integer())
                return it->get<int>();
            return fallback;
        }

        inline unsigned int GetUInt(const nlohmann::json& j, const char* key, unsigned int fallback = 0)
        {
            auto it = j.find(key);
            if (it != j.end() && it->is_number_unsigned())
                return it->get<unsigned int>();
            return fallback;
        }

        inline long long GetLong(const nlohmann::json& j, const char* key, long long fallback = 0)
        {
            auto it = j.find(key);
            if (it != j.end() && it->is_number_integer())
                return it->get<long long>();
            return fallback;
        }

        inline float GetFloat(const nlohmann::json& j, const char* key, float fallback = 0.0f)
        {
            auto it = j.find(key);
            if (it != j.end() && it->is_number())
                return it->get<float>();
            return fallback;
        }

        inline nlohmann::json FloatsToJson(const float* values, int count)
        {
            nlohmann::json result = nlohmann::json::array();
            for (int i = 0; i < count; i++)
                result.push_back(values[i]);
            return result;
        }

        inline bool GetFloats(const nlohmann::json& j, const char* key, float* out, int count)
        {
            auto it = j.find(key);
            if (it == j.end() || it->is_array() == false || it->size() != count)
                return false;

            for (int i = 0; i < count; i++)
            {
                if ((*it)[i].is_number() == false)
                    return false;
            }
            for (int i = 0; i < count; i++)
                out[i] = (*it)[i].get<float>();
            return true;
        }

        inline nlohmann::json Vec3ToJson(const glm::vec3& v)
        {
            return FloatsToJson(&v.x, 3);
        }

        inline glm::vec3 GetVec3(const nlohmann::json& j, const char* key, const glm::vec3& fallback)
        {
            glm::vec3 result = fallback;
            GetFloats(j, key, &result.x, 3);
            return result;
        }

        inline std::vector<std::string> GetStringArray(const nlohmann::json& j, const char* key)
        {
            std::vector<std::string> result;
            auto it = j.find(key);
            if (it != j.end() && it->is_array())
            {
                for (const auto& element : *it)
                    if (element.is_string())
                        result.push_back(element.get<std::string>());
            }
            return result;
        }
    }

} // namespace BigBox
