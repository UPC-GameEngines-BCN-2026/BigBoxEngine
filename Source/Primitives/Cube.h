#pragma once

#include "Primitives/Primitives.h"

class Cube : public Primitive
{
public:
	Cube();

	void Draw(const glm::mat4& view,
		const glm::mat4& projection) override;

private:
	void CreateMesh();

};