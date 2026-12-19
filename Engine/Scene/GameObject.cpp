#include <algorithm>


#include "Scene/GameObject.h"
#include "Primitives/Primitives.h"
#include "Render/Mesh.h"
#include "Core/JsonUtils.h"
#include "Core/Log.h"
#include "Core/UUID.h"
#include "Scene/ComponentType.h"
#include "Math/Geometry.h"


namespace BigBox
{

	GameObject::GameObject(std::string name, std::unique_ptr<Primitive> primitive)
		: m_name(std::move(name)), m_primitive(std::move(primitive))
	{
		m_uid = GenerateUUID();
	}

	GameObject::GameObject(std::string name, std::shared_ptr<Mesh> mesh)
		: m_name(std::move(name))
	{
		m_meshComponent.mesh = std::move(mesh);
		m_uid = GenerateUUID();
	}
	GameObject::GameObject(std::string name) : m_name(std::move(name)) {
		m_uid = GenerateUUID();
	}

	GameObject::~GameObject() = default;

	glm::mat4 GameObject::GetWorldMatrix()const {
		const glm::mat4 localMatrix = m_transform.GetMatrix();
		return m_parent != nullptr ? m_parent->GetWorldMatrix() * localMatrix : localMatrix;
	}

	bool GameObject::IsDescendantOf(const GameObject* ancestor) const {
		for (const GameObject* parent = m_parent; parent != nullptr; parent = parent->m_parent) {
			if (parent == ancestor) {
				return true;
			}
		}
		return false;
	}

	bool GameObject::SetParent(GameObject* newParent, bool keepWorldTransform) {
		if (newParent == m_parent) {
			return false;
		}
		if (newParent == this || (newParent != nullptr && newParent->IsDescendantOf(this))) {
			return false;
		}
		const glm::mat4 world = GetWorldMatrix();

		if (m_parent != nullptr) {
			std::vector<GameObject*>& siblings = m_parent->m_children;
			siblings.erase(std::remove(siblings.begin(), siblings.end(), this), siblings.end());
		}

		m_parent = newParent;
		if (m_parent != nullptr) {
			m_parent->m_children.push_back(this);
		}
		if (keepWorldTransform) {
			//new local transform = inverse(newParent->GetWorldMatrix()) * world
			const glm::mat4 local = (m_parent != nullptr) ? glm::inverse(m_parent->GetWorldMatrix()) * world : world;
			m_transform.SetTransformMatrix(local);
		}
		return true;
	}

	bool GameObject::GetLocalBounds(glm::vec3& outMin, glm::vec3& outMax) const
	{
		if (m_primitive != nullptr) {
			outMin = m_primitive->GetAabbMin();
			outMax = m_primitive->GetAabbMax();
			return true;
		}
		if (m_meshComponent.mesh != nullptr) {
			outMin = m_meshComponent.mesh->GetAabbMin();
			outMax = m_meshComponent.mesh->GetAabbMax();
			return true;
		}
		return false;
	}

	bool GameObject::GetWorldAABB(AABB& outAABB) const
	{
		glm::vec3 localMin, localMax;
		if (!GetLocalBounds(localMin, localMax))
			return false;
		outAABB = AABB(localMin, localMax).Transformed(GetWorldMatrix());
		return true;
	}

	void GameObject::Save(nlohmann::json& j) const
	{
		j["UID"] = m_uid;
		if (m_parent != nullptr)
			j["ParentUID"] = m_parent->GetUID();
		else
			j["ParentUID"] = 0;
		j["Name"] = m_name;
		m_transform.Save(j);

		nlohmann::json components = nlohmann::json::array();
		if (m_primitive != nullptr)
		{
			nlohmann::json component;
			component["Type"] = static_cast<int>(ComponentType::Primitive);
			component["Shape"] = PrimitiveTypeToName(m_primitiveType);
			components.push_back(component);
		}
		if (m_meshComponent.path != "")
		{
			nlohmann::json meshJson;
			m_meshComponent.Save(meshJson);
			components.push_back(meshJson);

			nlohmann::json materialJson;
			m_material.Save(materialJson);
			components.push_back(materialJson);
		}
		if (m_camera != nullptr) {
			nlohmann::json cameraJson;
			m_camera->Save(cameraJson);
			components.push_back(cameraJson);
		}
		j["Components"] = components;
	}

	void GameObject::Load(const nlohmann::json& j)
	{
		m_name = JsonUtils::GetString(j, "Name", m_name);
		m_uid = JsonUtils::GetUInt(j, "UID", m_uid);
		m_transform.Load(j);

		auto components = j.find("Components");
		if (components == j.end() || components->is_array() == false)
			return;

		for (int i = 0; i < components->size(); i++)
		{
			const nlohmann::json& component = (*components)[i];
			int type = JsonUtils::GetInt(component, "Type", -1);

			if (type == static_cast<int>(ComponentType::Mesh))
			{
				m_meshComponent.Load(component);
			}
			else if (type == static_cast<int>(ComponentType::Material))
			{
				m_material.Load(component);
			}
			else if (type == static_cast<int>(ComponentType::Primitive))
			{
				std::string shape = JsonUtils::GetString(component, "Shape");
				for (int p = 0; p < static_cast<int>(PrimitiveType::Count); p++)
				{
					if (shape == PrimitiveTypeToName(static_cast<PrimitiveType>(p)))
					{
						m_primitiveType = static_cast<PrimitiveType>(p);
						m_primitive = CreatePrimitive(m_primitiveType);
					}
				}
				if (m_primitive == nullptr)
					BB_WARN("'%s' has an unknown shape '%s'", m_name.c_str(), shape.c_str());
			}
			else if (type == static_cast<int>(ComponentType::Camera)) {
				AddCameraComponent()->Load(component);
			}
			else
			{
				BB_WARN("'%s' has an unknown component", m_name.c_str());
			}
		}
	}

	CameraComponent* GameObject::AddCameraComponent() {
		if (m_camera == nullptr)
			m_camera = std::make_unique<CameraComponent>();
		return m_camera.get();
	}


	void GameObject::Draw(const glm::mat4& view, const glm::mat4& projection)
	{
		if (!m_primitive)
			return;

		m_primitive->Draw(GetWorldMatrix(), view, projection);
	}

} //namespace BigBox
