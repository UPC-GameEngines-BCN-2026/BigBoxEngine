#pragma once

#include <memory>
#include <vector>

#include "Camera/Camera.h"
#include "Primitives/PrimitivesType.h"

namespace BigBox
{

	class GameObject;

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

		const std::vector<std::unique_ptr<GameObject>>& GetGameObjects() const {
			return m_gameObjects;
		}

	private:
		Camera m_camera;

		std::vector<std::unique_ptr<GameObject>> m_gameObjects;
	
		int m_createdCount[static_cast<int>(PrimitiveType::Count)] = {};

	};

} // namespace BigBox
