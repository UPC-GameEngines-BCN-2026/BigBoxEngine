#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <nlohmann/json_fwd.hpp>

#include "Camera/Camera.h"
#include "Primitives/PrimitivesType.h"
#include "Resources/ModelImporter.h"

namespace BigBox
{

	class GameObject;
	class Shader;
	class Texture;

	// The objects of the world and the camera that looks at them.
	// Renders into whatever framebuffer is currently bound, so it doesn't care if it is shown in an editor window or in the game window.
	class Scene
	{
	public:
		Scene();
		~Scene();

		void SetViewportSize(float width, float height);
		void Render(int width, int height);

		Camera& GetCamera() {
			return m_camera;
		}

		GameObject* CreateGameObject(PrimitiveType type);
		void DestroyGameObject(GameObject* gameObject);

		GameObject* LoadModel(const std::string& path, bool useNodeTransforms = false, const ModelImportSettings& settings = {});

		GameObject* Raycast(const glm::vec3& origin, const glm::vec3& direction) const;

		bool ApplyTexture(GameObject& gameObject, const std::string& path);

		const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const {
			return m_gameObjects;
		}

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);
		void Clear();

	private:
		void SaveGameObject(const GameObject& gameObject, nlohmann::json& list) const;
		void DrawMesh(const GameObject& gameObject, const glm::mat4& view, const glm::mat4& projection) const;

		Camera m_camera;

		std::vector<std::unique_ptr<GameObject>> m_gameObjects;

		int m_createdCount[static_cast<int>(PrimitiveType::Count)] = {};

		std::unique_ptr<Shader> m_meshShader;
		std::unique_ptr<Shader> m_lineShader;
		std::shared_ptr<Texture> m_checkersTexture;
	};

} // namespace BigBox
