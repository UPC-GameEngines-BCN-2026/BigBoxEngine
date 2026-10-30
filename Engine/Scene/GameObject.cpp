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

	void GameObject::Draw(const glm::mat4& view, const glm::mat4& projection)
	{
		if (!m_primitive)
			return;

		m_primitive->SetPosition(m_transform.position);
		m_primitive->SetRotation(m_transform.rotation);
		m_primitive->SetScale(m_transform.scale);
		m_primitive->Draw(view, projection);
	}

} //namespace BigBox
