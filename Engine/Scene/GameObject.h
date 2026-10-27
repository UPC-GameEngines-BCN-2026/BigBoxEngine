#pragma once

#include <memory>
#include <string>
#include <utility>

#include <glm/glm.hpp>
#include "Scene/Transform.h"


namespace BigBox
{
	class Primitive;

	class GameObject
	{
	public:
		GameObject(std::string name, std::unique_ptr<Primitive> primitive);
		~GameObject();

		GameObject(const GameObject&) = delete;
		GameObject& operator=(const GameObject&) = delete;

		const std::string& GetName() const {
			return m_name;
		}

		void SetName(const std::string& name) {
			m_name = name;
		}

		Primitive* GetPrimitive() const {
			return m_primitive.get();
		}
		
		// Read and modify accessor for the Transform component
		Transform& GetTransform() {
			return m_transform;
		}
		// Read-only accessor for the Transform component:: this is default
		const Transform& GetTransform() const {
			return m_transform;
		}

		void Draw(const glm::mat4& view, const glm::mat4& projection);

	private:
		Transform m_transform;
		std::string m_name;
		std::unique_ptr<Primitive> m_primitive;
	};
} //namespace BigBox