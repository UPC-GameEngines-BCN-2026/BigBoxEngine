#pragma once

#include "Primitives/Primitives.h"
#include "Shaders/Shader.h"

namespace BigBox
{

    class Sphere : public Primitive
    {
    public:
        Sphere();
        ~Sphere() override;

        void Draw(
            const glm::mat4& view,
            const glm::mat4& projection
        ) override;

    private:
        void CreateMesh();

    private:
	    Shader* m_shader = nullptr;

	    int m_segments = 32;
	    int m_rings = 16;
    };

} // namespace BigBox
