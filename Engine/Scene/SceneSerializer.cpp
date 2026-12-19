#include "Scene/SceneSerializer.h"

#include "Core/FileUtils.h"
#include "Core/JsonUtils.h"
#include "Core/Log.h"
#include "Scene/GameObject.h"
#include "Scene/Scene.h"

namespace BigBox
{

	static const int SCENE_VERSION = 2;

	bool SceneSerializer::SaveScene(const Scene& scene, const std::string& path)
	{
		nlohmann::json file;
		file["Version"] = SCENE_VERSION;
		scene.Save(file);

		if (FileUtils::SaveFile(path, JsonUtils::ToText(file)) == false)
		{
			BB_ERROR("Could not save the scene '%s': %s", path.c_str(), SDL_GetError());
			return false;
		}

		BB_LOG("Scene saved to '%s' (%d GameObjects)", path.c_str(), static_cast<int>(scene.GetGameObjects().size()));
		return true;
	}

	bool SceneSerializer::LoadScene(Scene& scene, const std::string& path)
	{
		nlohmann::json file;
		if (JsonUtils::LoadJsonFile(path.c_str(), file) == false)
		{
			BB_ERROR("Could not read the scene '%s'", path.c_str());
			return false;
		}

		auto list = file.find("Game Objects");
		if (list == file.end() || list->is_array() == false || JsonUtils::GetInt(file, "Version") != SCENE_VERSION)
		{
			BB_ERROR("'%s' is not a valid scene file", path.c_str());
			return false;
		}

		scene.Load(file);
		BB_LOG("Scene '%s' loaded (%d GameObjects)", path.c_str(), static_cast<int>(scene.GetGameObjects().size()));
		return true;
	}

}
