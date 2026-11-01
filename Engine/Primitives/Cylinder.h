#pragma once

#include "Primitives/Primitives.h"
#include "Shaders/Shader.h"

namespace BigBox
{

	class Cylinder : public Primitive
	{
	public:
		Cylinder();
		~Cylinder() override;

		void Draw(const glm::mat4& model, const glm::mat4& view, const glm::mat4& projection) override;

	private:
		void CreateMesh();

	private:
		Shader* m_shader = nullptr;

		int m_segments = 32;
	};

} // namespace BigBox
