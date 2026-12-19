#include "Scene/MeshComponent.h"

#include "Core/JsonUtils.h"
#include "Core/Log.h"
#include "Resources/Library.h"
#include "Scene/ComponentType.h"

namespace BigBox
{

	void MeshComponent::Save(nlohmann::json& j) const
	{
		j["Type"] = static_cast<int>(ComponentType::Mesh);
		j["Path"] = path;
		j["Source"] = source;
		j["VertexNormals"] = showVertexNormals;
		j["FaceNormals"] = showFaceNormals;
	}

	void MeshComponent::Load(const nlohmann::json& j)
	{
		path = JsonUtils::GetString(j, "Path");
		source = JsonUtils::GetString(j, "Source");
		showVertexNormals = JsonUtils::GetBool(j, "VertexNormals");
		showFaceNormals = JsonUtils::GetBool(j, "FaceNormals");

		mesh = Library::GetMesh(path, source);
		if (mesh == nullptr)
			BB_WARN("The mesh '%s' could not be loaded", path.c_str());
	}

}
