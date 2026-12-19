#pragma once

#include <string>

namespace BigBox
{

	class Scene;

	namespace SceneSerializer
	{
		bool SaveScene(const Scene& scene, const std::string& path);
		bool LoadScene(Scene& scene, const std::string& path);
	}

}
