#include "RdtLips.h"

namespace
{
	struct FMouth
	{
		uint32 Id;
		const char* Open;
	};
	const FMouth Mouths[] = {
#include "RdtLips.inl"
	};
}

const char* RdtLips::Find(uint32 Id)
{
	static const TMap<uint32, const char*> Known = []
	{
		TMap<uint32, const char*> Made;
		for (const FMouth& Mouth : Mouths)
		{
			Made.Add(Mouth.Id, Mouth.Open);
		}
		return Made;
	}();
	return Known.FindRef(Id);
}

int32 RdtLips::Count()
{
	return UE_ARRAY_COUNT(Mouths);
}
