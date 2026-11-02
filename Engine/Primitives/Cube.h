#pragma once

#include "Primitives/Primitives.h"
#include "Shaders/Shader.h"

namespace BigBox
{

	class Cube : public Primitive
	{
	public:
		Cube();
		~Cube() override;

		void Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection) override;

	private:
		void CreateMesh();

	private:
		Shader* m_shader = nullptr;
	};

} // namespace BigBox
