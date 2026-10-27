#pragma once

#include <memory>
#include <string>
#include <utility>

#include <glm/glm.hpp>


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

		void Draw(const glm::mat4& view, const glm::mat4& projection);

	private:
		std::string m_name;
		std::unique_ptr<Primitive> m_primitive;
	};
} //namespace BigBox