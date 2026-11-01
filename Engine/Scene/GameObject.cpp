#include <algorithm>


#include "Scene/GameObject.h"
#include "Primitives/Primitives.h"
#include "Render/Mesh.h"


namespace BigBox
{

	GameObject::GameObject(std::string name, std::unique_ptr<Primitive> primitive)
		: m_name(std::move(name)), m_primitive(std::move(primitive))
	{
	}

	GameObject::GameObject(std::string name, std::shared_ptr<Mesh> mesh)
		: m_name(std::move(name))
	{
		m_meshComponent.mesh = std::move(mesh);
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


	void GameObject::Draw(const glm::mat4& view, const glm::mat4& projection)
	{
		if (!m_primitive)
			return;

		m_primitive->Draw(GetWorldMatrix(), view, projection);
	}

} //namespace BigBox
