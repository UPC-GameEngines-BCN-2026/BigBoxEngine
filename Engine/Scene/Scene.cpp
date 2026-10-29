#include <algorithm>
#include <string>

#include "Scene/Scene.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

#include "Scene/GameObject.h"
#include "Primitives/Cube.h"
#include "Primitives/Sphere.h"
#include "Primitives/Pyramid.h"
#include "Primitives/Cylinder.h"
#include "Core/Log.h"

namespace BigBox
{

	Scene::Scene()
		: m_camera(800, 600)
	{
	}

	Scene::~Scene() = default;

	void Scene::SetViewportSize(float width, float height)
	{
		m_camera.SetSize(width, height);
	}

	void Scene::Render(int width, int height)
	{
		glViewport(0, 0, width, height);

		glEnable(GL_DEPTH_TEST);

		glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		//3D scene rendering
		glm::mat4 view = m_camera.GetViewMatrix();
		glm::mat4 projection = m_camera.GetProjectionMatrix();

		for (std::unique_ptr<GameObject>& gameObject : m_gameObjects)
			gameObject->Draw(view, projection);
	}

	GameObject* Scene::CreateGameObject(PrimitiveType type)
	{
		std::unique_ptr<Primitive> primitive;
		switch (type)
		{
		case PrimitiveType::Cube:
			primitive = std::make_unique<Cube>();
			break;
		case PrimitiveType::Sphere:
			primitive = std::make_unique<Sphere>();
			break;
		case PrimitiveType::Cylinder:
			primitive = std::make_unique<Cylinder>();
			break;
		case PrimitiveType::Pyramid:
			primitive = std::make_unique<Pyramid>();
			break;
		default:
			return nullptr;
		}

		int& count = m_createdCount[static_cast<int>(type)];
		std::string name = PrimitiveTypeToName(type);
		if (count > 0)
			name += " " + std::to_string(count);
		++count; //we update count after using it to name the object, so we start counting from 1

		m_gameObjects.push_back(std::make_unique<GameObject>(std::move(name), std::move(primitive)));
		GameObject* created = m_gameObjects.back().get();
		const glm::vec3& pos = created->GetTransform().position;
		BB_LOG("%s created at (%.2f, %.2f, %.2f)", created->GetName().c_str(), pos.x, pos.y, pos.z);
		return created;
	}

	void Scene::DestroyGameObject(GameObject* gameObject) {
		auto it = std::find_if(m_gameObjects.begin(), m_gameObjects.end(), [gameObject](const std::unique_ptr<GameObject>& object) {
			return object.get() == gameObject;
			});

		if (it != m_gameObjects.end())
			m_gameObjects.erase(it); //unique_ptr deletes GameObject -> Primitive -> Mesh -> OpenGL buffers
	}


} // namespace BigBox
