#pragma once

#include "Primitives/Primitive.h"

class Sphere : public Primitive
{
public:
    Sphere();
    ~Sphere() override;

    void Draw(const glm::mat4& view,
        const glm::mat4& projection) override;

private:
    void CreateMesh();

    int m_segments;
    int m_rings;
};