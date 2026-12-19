#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <nlohmann/json_fwd.hpp>

#include "Camera/Camera.h"
#include "Primitives/PrimitivesType.h"
#include "Resources/ModelImporter.h"
#include "Scene/Octree.h"

namespace BigBox
{

	class GameObject;
	class Shader; 
	class DebugDraw;
	class Texture;

	struct SceneDebugSettings {
		bool frustumCulling = true;
		bool useOctree = true;
		bool cullWithGameCamera = true;   // scene view: cull with the game camera (so you can watch it work) or with the scene camera
		bool drawBoundingBoxes = true;
		bool drawGameCameraFrustum = true;
		bool drawOctree = false;
	};

	// The objects of the world and the camera that looks at them.
	// Renders into whatever framebuffer is currently bound, so it doesn't care if it is shown in an editor window or in the game window.
	class Scene
	{
	public:
		Scene();
		~Scene();

		void SetViewportSize(float width, float height);
		void Render(int width, int height);
		void RenderGame(int width, int height);

		Camera& GetCamera() {
			return m_camera;
		}

		GameObject* CreateGameObject(PrimitiveType type);
		GameObject* CreateEmpty(GameObject* parent = nullptr);
		void DestroyGameObject(GameObject* gameObject);

		GameObject* LoadModel(const std::string& path, bool useNodeTransforms = false, const ModelImportSettings& settings = {});

		GameObject* Raycast(const glm::vec3& origin, const glm::vec3& direction) const;
		
		SceneDebugSettings& GetDebugSettings() { return m_debug; }
		int GetDrawnCount() const { return m_drawnCount; }

		bool ApplyTexture(GameObject& gameObject, const std::string& path);

		const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const {
			return m_gameObjects;
		}

		void Save(nlohmann::json& j) const;
		void Load(const nlohmann::json& j);
		void Clear();

		GameObject* CreateCamera();
		GameObject* GetGameCamera() const; // first GameObject with a Camera component


	private:
		void SaveGameObject(const GameObject& gameObject, nlohmann::json& list) const;
		void DrawMesh(const GameObject& gameObject, const glm::mat4& view, const glm::mat4& projection) const;

		Camera m_camera;

		std::vector<std::unique_ptr<GameObject>> m_gameObjects;

		int m_createdCount[static_cast<int>(PrimitiveType::Count)] = {};
		int m_emptyCount = 0;

		std::unique_ptr<Shader> m_meshShader;
		std::unique_ptr<Shader> m_lineShader;
		std::shared_ptr<Texture> m_checkersTexture;

		void DrawGameObject(GameObject& gameObject, const glm::mat4& view, const glm::mat4& projection);
		void CollectVisible(const Frustum* cullFrustum, std::vector<GameObject*>& out);
		void RebuildOctree();

		SceneDebugSettings m_debug;
		std::unique_ptr<DebugDraw> m_debugDraw;
		Octree m_octree;
		int m_drawnCount = 0;
	};

} // namespace BigBox
