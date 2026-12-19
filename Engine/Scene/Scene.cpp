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
#include "Render/DebugDraw.h"
#include "Math/Geometry.h"



namespace BigBox
{

	static const char* MESH_VERTEX_SHADER_PATH   = "Assets/Shaders/mesh.vert";
	static const char* MESH_FRAGMENT_SHADER_PATH = "Assets/Shaders/mesh.frag";
	static const char* LINE_VERTEX_SHADER_PATH   = "Assets/Shaders/basic.vert";
	static const char* LINE_FRAGMENT_SHADER_PATH = "Assets/Shaders/basic.frag";

	static const glm::vec3 FACE_NORMALS_COLOR(0.13f, 0.75f, 0.75f);
	static const glm::vec3 VERTEX_NORMALS_COLOR(0.6f, 0.9f, 0.65f);
	static const glm::vec3 NORMAL_POINTS_COLOR(1.0f, 0.55f, 0.0f);
	static const float NORMAL_POINT_SIZE = 4.0f;

	static const glm::vec3 AABB_VISIBLE_COLOR(0.2f, 0.9f, 0.2f);
	static const glm::vec3 AABB_CULLED_COLOR(0.9f, 0.2f, 0.2f);
	static const glm::vec3 FRUSTUM_COLOR(1.0f, 1.0f, 0.2f);
	static const glm::vec3 OCTREE_COLOR(0.3f, 0.5f, 1.0f);

	Scene::Scene()
		: m_camera(800, 600)
	{
		m_meshShader = std::make_unique<Shader>(MESH_VERTEX_SHADER_PATH, MESH_FRAGMENT_SHADER_PATH);
		m_lineShader = std::make_unique<Shader>(LINE_VERTEX_SHADER_PATH, LINE_FRAGMENT_SHADER_PATH);
		m_checkersTexture = Texture::CreateCheckers();
		m_debugDraw = std::make_unique<DebugDraw>();
		CreateCamera();
	}

	Scene::~Scene() = default;

	void Scene::SetViewportSize(float width, float height)
	{
		m_camera.SetSize(width, height);
	}

	void Scene::Render(int width, int height) {
		glViewport(0, 0, width, height);

		glEnable(GL_DEPTH_TEST);

		glClearColor(0.15f, 0.15f, 0.15f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		//3D scene rendering
		glm::mat4 view = m_camera.GetViewMatrix();
		glm::mat4 projection = m_camera.GetProjectionMatrix();

		RebuildOctree();

		// Which frustum culls the scene view: the game camera's, or the scene camera's own
		GameObject* gameCamera = GetGameCamera();
		Frustum cullFrustum(projection * view);
		if (m_debug.cullWithGameCamera && gameCamera != nullptr)
			cullFrustum = gameCamera->GetCameraComponent()->GetFrustum(*gameCamera);

		std::vector<GameObject*> visible;
		CollectVisible(m_debug.frustumCulling ? &cullFrustum : nullptr, visible);
		for (GameObject* gameObject : visible)
			DrawGameObject(*gameObject, view, projection);
		m_drawnCount = static_cast<int>(visible.size());

		// Debug drawing (scene view only)
		if (m_debug.drawBoundingBoxes)
		{
			for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
			{
				AABB box;
				if (!gameObject->GetWorldAABB(box))
					continue;
				const bool inside = !m_debug.frustumCulling || cullFrustum.Intersects(box);
				m_debugDraw->AddAABB(box, inside ? AABB_VISIBLE_COLOR : AABB_CULLED_COLOR);
			}
		}
		if (m_debug.drawOctree)
			m_octree.AddDebugLines(*m_debugDraw, OCTREE_COLOR);
		if (m_debug.drawGameCameraFrustum && gameCamera != nullptr)
			m_debugDraw->AddFrustum(gameCamera->GetCameraComponent()->GetFrustum(*gameCamera), FRUSTUM_COLOR);

		m_debugDraw->Flush(*m_lineShader, view, projection);
	}

	void Scene::DrawGameObject(GameObject& gameObject, const glm::mat4& view, const glm::mat4& projection) {
		if (gameObject.GetPrimitive() != nullptr)
			gameObject.Draw(view, projection);
		else if (gameObject.GetMeshComponent().mesh != nullptr)
			DrawMesh(gameObject, view, projection);
	}

	void Scene::CollectVisible(const Frustum* cullFrustum, std::vector<GameObject*>& out) {
		if (cullFrustum != nullptr && m_debug.useOctree)
		{
			m_octree.CollectIntersecting(*cullFrustum, out);
			return;
		}

		for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
		{
			AABB box;
			if (!gameObject->GetWorldAABB(box))
				continue; // nothing to draw
			if (cullFrustum == nullptr || cullFrustum->Intersects(box))
				out.push_back(gameObject.get());
		}
	}

	void Scene::RebuildOctree() {
		if (m_debug.useOctree)
			m_octree.Build(m_gameObjects);
		else
			m_octree.Clear();
	}

	void Scene::RenderGame(int width, int height) {
		glViewport(0, 0, width, height);
		glEnable(GL_DEPTH_TEST);
		glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		GameObject* cameraObject = GetGameCamera();
		if (cameraObject == nullptr)
			return;

		CameraComponent& camera = *cameraObject->GetCameraComponent();
		camera.aspect = static_cast<float>(width) / static_cast<float>(height);
		const glm::mat4 view = camera.GetViewMatrix(*cameraObject);
		const glm::mat4 projection = camera.GetProjectionMatrix();

		RebuildOctree();

		const Frustum frustum(projection * view);
		std::vector<GameObject*> visible;
		CollectVisible(m_debug.frustumCulling ? &frustum : nullptr, visible);
		for (GameObject* gameObject : visible)
			DrawGameObject(*gameObject, view, projection);
	}

	GameObject* Scene::Raycast(const glm::vec3& origin, const glm::vec3& direction) const
	{
		// Broad phase: the octree gives the candidates whose world AABB the ray hits
		std::vector<GameObject*> candidates;
		if (!m_octree.IsEmpty())
			m_octree.CollectIntersecting(origin, direction, candidates);
		else
			for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
				candidates.push_back(gameObject.get());

		// Narrow phase: exact test in each object's local space (same as the old raycast)
		GameObject* closestObject = nullptr;
		float closestDistance = FLT_MAX;
		for (GameObject* gameObject : candidates)
		{
			glm::vec3 aabbMin, aabbMax;
			if (!gameObject->GetLocalBounds(aabbMin, aabbMax))
				continue;

			const glm::mat4 toLocal = glm::inverse(gameObject->GetWorldMatrix());
			const glm::vec3 localOrigin = glm::vec3(toLocal * glm::vec4(origin, 1.0f));
			const glm::vec3 localDirection = glm::vec3(toLocal * glm::vec4(direction, 0.0f));

			float distance;
			if (RayIntersectsAABB(localOrigin, localDirection, AABB(aabbMin, aabbMax), distance) && distance < closestDistance)
			{
				closestDistance = distance;
				closestObject = gameObject;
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
		std::vector<GameObject*> created(importedMeshes.size(), nullptr);
		for (int i = 0; i < importedMeshes.size(); i++)
		{
			const ImportedMesh& node = importedMeshes[i];
			if (node.mesh != nullptr)
				m_gameObjects.push_back(std::make_unique<GameObject>(node.name, node.mesh));
			else
				m_gameObjects.push_back(std::make_unique<GameObject>(node.name));   // empty group node
			GameObject* go = m_gameObjects.back().get();
			created[i] = go;

			if (node.mesh != nullptr)
			{
				go->GetMeshComponent().path = node.meshPath;
				go->GetMeshComponent().source = source;
				go->GetMaterial().albedo = node.texture;
			}

			if (node.parent < 0)
			{
				// root: import settings (+ the node's own matrix if useNodeTransforms)
				glm::mat4 rootMatrix = useNodeTransforms ? importMatrix * node.transform : importMatrix;
				go->GetTransform().SetTransformMatrix(rootMatrix);
			}
			else
			{
				go->GetTransform().SetTransformMatrix(node.transform);   // local transform
				go->SetParent(created[node.parent], false);              // false: transform is already local
			}
		}
		return created.empty() ? nullptr : created[0];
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

	GameObject* Scene::CreateCamera() {
		m_gameObjects.push_back(std::make_unique<GameObject>("Camera"));
		GameObject* camera = m_gameObjects.back().get();
		camera->AddCameraComponent();
		camera->GetTransform().position = glm::vec3(0.0f, 1.0f, 8.0f); // looks down -Z, towards the origin
		BB_LOG("Camera created");
		return camera;
	}

	GameObject* Scene::GetGameCamera() const {
		for (const std::unique_ptr<GameObject>& gameObject : m_gameObjects)
			if (gameObject->GetCameraComponent() != nullptr)
				return gameObject.get();
		return nullptr;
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
	
	GameObject* Scene::CreateEmpty(GameObject* parent) {
		std::string name = "GameObject";
		if (m_emptyCount > 0)
			name += " " + std::to_string(m_emptyCount);
		++m_emptyCount;

		m_gameObjects.push_back(std::make_unique<GameObject>(std::move(name)));
		GameObject* created = m_gameObjects.back().get();

		if (parent != nullptr)
		{
			// keepWorldTransform = false: local transform stays at identity, so the child sits at its parent's origin
			created->SetParent(parent, false);
			BB_LOG("%s created as a child of %s", created->GetName().c_str(), parent->GetName().c_str());
		}
		else
		{
			BB_LOG("%s created", created->GetName().c_str());
		}
		return created;
	}

	void Scene::DestroyGameObject(GameObject* gameObject) {
		m_octree.Clear();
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
		m_octree.Clear();
		m_gameObjects.clear();
		for (int i = 0; i < static_cast<int>(PrimitiveType::Count); i++)
			m_createdCount[i] = 0;
		m_emptyCount = 0;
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
		counts["Empty"] = m_emptyCount;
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
			m_emptyCount = JsonUtils::GetInt(*counts, "Empty");
		}

		auto list = j.find("Game Objects");
		if (list == j.end() || list->is_array() == false)
			return;

		std::map<unsigned int, GameObject*> objectsByUID;
		std::vector<unsigned int> parents;

		for (int i = 0; i < list->size(); i++)
		{
			m_gameObjects.push_back(std::make_unique<GameObject>("GameObject"));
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
