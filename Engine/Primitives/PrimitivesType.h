#pragma once


/*

	if we add a new primitive type, we need to add it here
	and in the PrimitiveTypeToName function.

*/
namespace BigBox
{
	enum class PrimitiveType
	{
		Cube,
		Sphere,
		Cylinder,
		Pyramid,
		Count //not  a primitive, just a counter of how many primitives we have, useful for iterating over the enum
	};

	inline const char* PrimitiveTypeToName(PrimitiveType type)
	{
		switch (type)
		{
		case PrimitiveType::Cube:     return "Cube";
		case PrimitiveType::Sphere:   return "Sphere";
		case PrimitiveType::Cylinder: return "Cylinder";
		case PrimitiveType::Pyramid:  return "Pyramid";
		default:                      return "Unknown";
		}
	}
} //namespace BigBox