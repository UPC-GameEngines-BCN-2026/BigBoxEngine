#include "Scene/Material.h"

#include "Core/JsonUtils.h"
#include "Core/Log.h"
#include "Render/Texture.h"
#include "Resources/Library.h"
#include "Scene/ComponentType.h"

namespace BigBox
{

	void Material::Save(nlohmann::json& j) const
	{
		j["Type"] = static_cast<int>(ComponentType::Material);
		j["Tint"] = JsonUtils::Vec3ToJson(color);
		j["UseCheckers"] = useCheckers;

		if (albedo != nullptr)
		{
			j["Path"] = albedo->GetLibraryPath();
			j["Source"] = albedo->GetPath();
			j["MinFilter"] = static_cast<int>(albedo->GetMinFilter());
			j["MagFilter"] = static_cast<int>(albedo->GetMagFilter());
		}
		else
		{
			j["Path"] = path;
			j["Source"] = source;
		}
	}

	static TextureFilter IntToFilter(int value, TextureFilter fallback)
	{
		if (value >= 0 && value < static_cast<int>(TextureFilter::Count))
			return static_cast<TextureFilter>(value);
		return fallback;
	}

	void Material::Load(const nlohmann::json& j)
	{
		color = JsonUtils::GetVec3(j, "Tint", color);
		useCheckers = JsonUtils::GetBool(j, "UseCheckers");
		path = JsonUtils::GetString(j, "Path");
		source = JsonUtils::GetString(j, "Source");

		if (path == "")
			return;

		TextureFilter minFilter = IntToFilter(JsonUtils::GetInt(j, "MinFilter", -1), TextureFilter::LinearMipmapLinear);
		TextureFilter magFilter = IntToFilter(JsonUtils::GetInt(j, "MagFilter", -1), TextureFilter::Linear);
		albedo = Library::GetTexture(path, source, minFilter, magFilter);
		if (albedo == nullptr)
			BB_WARN("The texture '%s' could not be loaded", path.c_str());
	}

}
