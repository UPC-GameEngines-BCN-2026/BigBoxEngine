#pragma once

#include <memory>

namespace BigBox
{
	class Mesh;

	struct MeshComponent
	{
		std::shared_ptr<Mesh> mesh;
		bool showVertexNormals = false;
		bool showFaceNormals = false;
	};

}
