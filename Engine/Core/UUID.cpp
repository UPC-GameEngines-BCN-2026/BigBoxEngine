#include "Core/UUID.h"

#include <random>

#define PCG_LITTLE_ENDIAN 1
#include "External/pcg/pcg_random.hpp"

namespace BigBox
{

	unsigned int GenerateUUID()
	{
		static pcg32 rng(std::random_device{}());

		unsigned int id = 0;
		while (id == 0)
			id = rng();
		return id;
	}

}
