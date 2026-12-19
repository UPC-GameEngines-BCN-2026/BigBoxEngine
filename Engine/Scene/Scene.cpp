#include <algorithm>
#include <string>
#include <cfloat>
#include <map>

#include "Scene/Scene.h"

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <SDL3/SDL.h>

#include "Scene/GameObject.h"
#include "Primitives/Primitives.h"
#include "Core/Log.h"
#include "Core/FileUtils.h"
#include "Core/JsonUtils.h"
#include "Core/UUID.h"
#include "Render/Mesh.h"
#include "Render/Texture.h"
#include "Resources/Library.h"
#include "Resources/ModelImporter.h"
#include "Shaders/Shader.h"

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

	GameObject* Scene::LoadModel(const std::string& path, bool useNodeTransforms, const ModelImportSettings& settings)
	{
		const std::string source = FileUtils::MakeRelative(path);
		std::vector<ImportedMesh> importedMeshes;
		if (!Library::LoadModel(source, importedMeshes))
		{
			if (!ModelImporter::Import(source, importedMeshes))
				return nullptr;
		}

		// Import settings (global scale, Z Up -> Y Up) applied on top of the node transform
		glm::mat4 importMatrix = glm::scale(glm::mat4(1.0f), glm::vec3(settings.globalScale));
		if (settings.axis == 1)
			importMatrix = glm::rotate(importMatrix, glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
		const bool hasImportMatrix = settings.globalScale != 1.0f || settings.axis == 1;

		GameObject* first = nullptr;
		for (int i = 0; i < importedMeshes.size(); i++)
		{
			m_gameObjects.push_back(std::make_unique<GameObject>(importedMeshes[i].name, importedMeshes[i].mesh));
			GameObject* gameObject = m_gameObjects.back().get();
			gameObject->GetMeshComponent().path = importedMeshes[i].meshPath;
			gameObject->GetMeshComponent().source = source;
			gameObject->GetMaterial().albedo = importedMeshes[i].texture;
			if (useNodeTransforms)
				gameObject->GetTransform().SetTransformMatrix(importMatrix * importedMeshes[i].transform);
			else if (hasImportMatrix)
				gameObject->GetTransform().SetTransformMatrix(importMatrix);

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

		std::shared_ptr<Texture> texture = Library::LoadTexture(FileUtils::MakeRelative(path));
		if (texture == nullptr)
			return false;

		gameObject.GetMaterial().albedo = std::move(texture);
		gameObject.GetMaterial().useCheckers = false;
		BB_LOG("Texture '%s' applied to '%s'", path.c_str(), gameObject.GetName().c_str());
		return true;
	}

	GameObject* Scene::CreateGameObject(PrimitiveType type)
	{
		std::unique_ptr<Primitive> primitive = CreatePrimitive(type);
		if (primitive == nullptr)
			return nullptr;

		int& count = m_createdCount[static_cast<int>(type)];
		std::string name = PrimitiveTypeToName(type);
		if (count > 0)
			name += " " + std::to_string(count);
		++count; //we update count after using it to name the object, so we start counting from 1

		m_gameObjects.push_back(std::make_unique<GameObject>(std::move(name), std::move(primitive)));
		GameObject* created = m_gameObjects.back().get();
		created->SetPrimitiveType(type);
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

	void Scene::Clear()
	{
		m_gameObjects.clear();
		for (int i = 0; i < static_cast<int>(PrimitiveType::Count); i++)
			m_createdCount[i] = 0;
	}

	void Scene::SaveGameObject(const GameObject& gameObject, nlohmann::json& list) const
	{
		nlohmann::json j;
		gameObject.Save(j);
		list.push_back(j);

		for (int i = 0; i < gameObject.GetChildren().size(); i++)
			SaveGameObject(*gameObject.GetChildren()[i], list);
	}

	void Scene::Save(nlohmann::json& j) const
	{
		nlohmann::json camera;
		m_camera.Save(camera);
		j["Camera"] = camera;

		nlohmann::json counts;
		for (int i = 0; i < static_cast<int>(PrimitiveType::Count); i++)
			counts[PrimitiveTypeToName(static_cast<PrimitiveType>(i))] = m_createdCount[i];
		j["CreatedCount"] = counts;

		nlohmann::json list = nlohmann::json::array();
		for (int i = 0; i < m_gameObjects.size(); i++)
		{
			if (m_gameObjects[i]->GetParent() == nullptr)
				SaveGameObject(*m_gameObjects[i], list);
		}
		j["Game Objects"] = list;
	}

	void Scene::Load(const nlohmann::json& j)
	{
		Clear();

		auto camera = j.find("Camera");
		if (camera != j.end())
			m_camera.Load(*camera);

		auto counts = j.find("CreatedCount");
		if (counts != j.end())
		{
			for (int i = 0; i < static_cast<int>(PrimitiveType::Count); i++)
				m_createdCount[i] = JsonUtils::GetInt(*counts, PrimitiveTypeToName(static_cast<PrimitiveType>(i)));
		}

		auto list = j.find("Game Objects");
		if (list == j.end() || list->is_array() == false)
			return;

		std::map<unsigned int, GameObject*> objectsByUID;
		std::vector<unsigned int> parents;

		for (int i = 0; i < list->size(); i++)
		{
			std::shared_ptr<Mesh> noMesh = nullptr;
			m_gameObjects.push_back(std::make_unique<GameObject>("GameObject", noMesh));
			GameObject* gameObject = m_gameObjects.back().get();
			gameObject->Load((*list)[i]);

			if (gameObject->GetUID() == 0 || objectsByUID.find(gameObject->GetUID()) != objectsByUID.end())
			{
				BB_WARN("'%s' has a repeated UID, a new one was generated", gameObject->GetName().c_str());
				gameObject->SetUID(GenerateUUID());
			}
			objectsByUID[gameObject->GetUID()] = gameObject;
			parents.push_back(JsonUtils::GetUInt((*list)[i], "ParentUID"));
		}

		for (int i = 0; i < parents.size(); i++)
		{
			if (parents[i] == 0)
				continue;

			if (objectsByUID.find(parents[i]) == objectsByUID.end())
				BB_WARN("The parent of '%s' was not found", m_gameObjects[i]->GetName().c_str());
			else
				m_gameObjects[i]->SetParent(objectsByUID[parents[i]], false);
		}
	}

} // namespace BigBox
