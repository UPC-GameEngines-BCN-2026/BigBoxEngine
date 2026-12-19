#include <algorithm>
#include <string>
#include <cfloat>

#include "Scene/Scene.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <SDL3/SDL.h>
#include <filesystem>

#include "Scene/GameObject.h"
#include "Primitives/Cube.h"
#include "Primitives/Sphere.h"
#include "Primitives/Pyramid.h"
#include "Primitives/Cylinder.h"
#include "Core/Log.h"
#include "Core/FileUtils.h"
#include "Render/Mesh.h"
#include "Render/Texture.h"
#include "Resources/ModelImporter.h"
#include "Shaders/Shader.h"

#ifndef BIGBOX_PROJECT_ROOT
#define BIGBOX_PROJECT_ROOT "."
#endif

namespace BigBox
{

	static const char* MESH_VERTEX_SHADER_PATH   = "Data/Shaders/mesh.vert";
	static const char* MESH_FRAGMENT_SHADER_PATH = "Data/Shaders/mesh.frag";
	static const char* LINE_VERTEX_SHADER_PATH   = "Data/Shaders/basic.vert";
	static const char* LINE_FRAGMENT_SHADER_PATH = "Data/Shaders/basic.frag";

	static const glm::vec3 FACE_NORMALS_COLOR(0.13f, 0.75f, 0.75f);
	static const glm::vec3 VERTEX_NORMALS_COLOR(0.6f, 0.9f, 0.65f);
	static const glm::vec3 NORMAL_POINTS_COLOR(1.0f, 0.55f, 0.0f);
	static const float NORMAL_POINT_SIZE = 4.0f;

	Scene::Scene()
		: m_camera(800, 600)
	{
		m_meshShader = std::make_unique<Shader>(MESH_VERTEX_SHADER_PATH, MESH_FRAGMENT_SHADER_PATH);
		m_lineShader = std::make_unique<Shader>(LINE_VERTEX_SHADER_PATH, LINE_FRAGMENT_SHADER_PATH);
		m_checkersTexture = Texture::CreateCheckers();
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
		{
			if (gameObject->GetPrimitive() != nullptr)
				gameObject->Draw(view, projection);
			else if (gameObject->GetMeshComponent().mesh != nullptr)
				DrawMesh(*gameObject, view, projection);
		}
	}

	static bool RayIntersectsAabb(const glm::vec3& rayOrigin, const glm::vec3& rayDirection, const glm::vec3& aabbMin, const glm::vec3& aabbMax, float& outDistance) {
		
		float tMin = 0.0;
		float tMax = FLT_MAX;

		for (int i = 0; i < 3; ++i) {
			if (std::abs(rayDirection[i]) < 1e-8) {
				if (rayOrigin[i] < aabbMin[i] || rayOrigin[i] > aabbMax[i])
					return false;
				continue;
			}
			else {
				float t1 = (aabbMin[i] - rayOrigin[i]) / rayDirection[i];
				float t2 = (aabbMax[i] - rayOrigin[i]) / rayDirection[i];
				if (t1 > t2) std::swap(t1, t2);
				tMin = std::max(tMin, t1);
				tMax = std::min(tMax, t2);
				if (tMin > tMax)
					return false;
			}
		}

		outDistance = tMin;
		return true;
	}

	GameObject* Scene::Raycast(const glm::vec3& origin, const glm::vec3& direction) const {
		
		GameObject* closestObject = nullptr;
		float closestDistance = FLT_MAX;

		for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects) {
			glm::vec3 aabbMin, aabbMax;
			if (!gameObject->GetLocalBounds(aabbMin, aabbMax))
				continue;

			const glm::mat4 toLocal			= inverse(gameObject->GetWorldMatrix());
			const glm::vec3 localOrigin		= glm::vec3(toLocal * glm::vec4(origin, 1.0f));
			const glm::vec3 localDirection	= glm::vec3(toLocal * glm::vec4(direction, 0.0f));

			float distance;
			if (RayIntersectsAabb(localOrigin, localDirection, aabbMin, aabbMax, distance) && distance < closestDistance) {
				if (distance < closestDistance) {
					closestDistance = distance;
					closestObject = gameObject.get();
				}
			}
		}
		return closestObject;
	}

	void Scene::DrawMesh(const GameObject& gameObject, const glm::mat4& view, const glm::mat4& projection) const
	{
		const MeshComponent& meshComponent = gameObject.GetMeshComponent();
		const Material& material = gameObject.GetMaterial();
		const glm::mat4 model = gameObject.GetWorldMatrix();

		const Texture* texture = material.useCheckers ? m_checkersTexture.get() : material.albedo.get();

		m_meshShader->Use();
		m_meshShader->SetMat4("model", model);
		m_meshShader->SetMat4("view", view);
		m_meshShader->SetMat4("projection", projection);
		m_meshShader->SetVec3("color", material.color);
		m_meshShader->SetInt("albedo", 0);
		if (texture != nullptr)
		{
			m_meshShader->SetInt("useTexture", 1);
			texture->Bind(0);
		}
		else
		{
			m_meshShader->SetInt("useTexture", 0);
		}

		meshComponent.mesh->Draw();

		Texture::Unbind(0);

		if (meshComponent.showVertexNormals || meshComponent.showFaceNormals)
		{
			m_lineShader->Use();
			m_lineShader->SetMat4("model", model);
			m_lineShader->SetMat4("view", view);
			m_lineShader->SetMat4("projection", projection);

			if (meshComponent.showVertexNormals)
			{
				m_lineShader->SetVec3("color", VERTEX_NORMALS_COLOR);
				meshComponent.mesh->DrawVertexNormals();
			}
			if (meshComponent.showFaceNormals)
			{
				m_lineShader->SetVec3("color", FACE_NORMALS_COLOR);
				meshComponent.mesh->DrawFaceNormals();
			}

			glPointSize(NORMAL_POINT_SIZE);
			m_lineShader->SetVec3("color", NORMAL_POINTS_COLOR);
			if (meshComponent.showVertexNormals)
				meshComponent.mesh->DrawVertexNormalPoints();
			if (meshComponent.showFaceNormals)
				meshComponent.mesh->DrawFaceNormalPoints();
			glPointSize(1.0f);
		}
	}

	GameObject* Scene::LoadModel(const std::string& path)
	{
		ModelImportSettings settings =
			ModelImporter::LoadImportSettings(path);

		return LoadModel(path, settings);
	}

	GameObject* Scene::LoadModel(
		const std::string& path,
		const ModelImportSettings& settings) 
	{
		// Generate the model copy inside Library
		std::filesystem::path sourcePath =
			std::filesystem::absolute(path);

		std::filesystem::path assetsPath =
			std::filesystem::path(BIGBOX_PROJECT_ROOT) / "Assets";

		std::filesystem::path relativePath =
			sourcePath.lexically_relative(assetsPath);

		std::filesystem::path importPath = sourcePath;

		// Only copy models located inside Assets
		if (!relativePath.empty() && *relativePath.begin() != "..")
		{
			std::filesystem::path libraryPath =
				std::filesystem::path(BIGBOX_PROJECT_ROOT)
				/ "Library" / relativePath;

			std::error_code error;

			std::filesystem::create_directories(
				libraryPath.parent_path(), error);

			if (!error)
			{
				std::filesystem::copy_file(
					sourcePath,
					libraryPath,
					std::filesystem::copy_options::overwrite_existing,
					error);
			}

			if (!error)
			{
				std::filesystem::path metaPath = path + ".meta";

				if (std::filesystem::exists(metaPath))
				{
					std::filesystem::copy_file(
						metaPath,
						libraryPath.string() + ".meta",
						std::filesystem::copy_options::overwrite_existing,
						error);
				}
			}

			if (error)
			{
				BB_ERROR("Could not generate Library model: %s",
					error.message().c_str());
			}
			else if (settings.useLibrary)
			{
				importPath = libraryPath;
			}
		}

		std::vector<ImportedMesh> importedMeshes;

		if (!ModelImporter::Import(importPath.string(), importedMeshes, settings))
			return nullptr;

		GameObject* first = nullptr;
		for (int i = 0; i < importedMeshes.size(); i++)
		{
			m_gameObjects.push_back(std::make_unique<GameObject>(importedMeshes[i].name, importedMeshes[i].mesh));
			GameObject* gameObject = m_gameObjects.back().get();
			gameObject->GetMaterial().albedo = importedMeshes[i].texture;

			if (i == 0)
				first = gameObject;
		}
		BB_LOG("Model '%s' loaded with %d meshes", FileUtils::GetFileName(path).c_str(), static_cast<int>(importedMeshes.size()));
		return first;
	}

	bool Scene::ApplyTexture(GameObject& gameObject, const std::string& path)
	{
		if (gameObject.GetMeshComponent().mesh == nullptr)
		{
			BB_WARN("'%s' has no mesh with texture coordinates, the texture can't be applied", gameObject.GetName().c_str());
			return false;
		}

		TextureImportSettings settings = Texture::LoadImportSettings(path);

		std::shared_ptr<Texture> texture =
			Texture::LoadFromFile(path, settings);	

		if (texture == nullptr) return false;

		gameObject.GetMaterial().albedo = std::move(texture);
		gameObject.GetMaterial().useCheckers = false;
		BB_LOG("Texture '%s' applied to '%s'", path.c_str(), gameObject.GetName().c_str());
		return true;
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
		
		const std::vector<GameObject*> children = gameObject->GetChildren();
		for (GameObject* child : children) {
			DestroyGameObject(child);
		}
		gameObject->SetParent(nullptr, false);
		
		auto it = std::find_if(m_gameObjects.begin(), m_gameObjects.end(), [gameObject](const std::unique_ptr<GameObject>& object) {
			return object.get() == gameObject;
			});

		if (it == m_gameObjects.end()) {
			BB_WARN("GameObject not found in the scene");
			return;
		}

		if (it != m_gameObjects.end()) {
			BB_LOG("GameObject '%s' destroyed", gameObject->GetName().c_str());
			m_gameObjects.erase(it); //unique_ptr deletes GameObject -> Primitive -> Mesh -> OpenGL buffers
		}
	}


} // namespace BigBox
