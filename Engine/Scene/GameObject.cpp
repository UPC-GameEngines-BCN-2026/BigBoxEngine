#include "Scene/GameObject.h"
#include "Primitives/Primitives.h"


namespace BigBox
{

	GameObject::GameObject(std::string name, std::unique_ptr<Primitive> primitive)
		: m_name(std::move(name)), m_primitive(std::move(primitive))
	{
	}

	GameObject::~GameObject() = default;

	void GameObject::Draw(const glm::mat4& view, const glm::mat4& projection)
	{
		if (m_primitive)
			m_primitive->Draw(view, projection);
	}

} //namespace BigBox