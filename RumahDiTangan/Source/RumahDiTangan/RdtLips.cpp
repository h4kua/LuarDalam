#include "RdtLips.h"

#include "RdtWords.h"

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
	const FMouth EnglishMouths[] = {
#include "RdtLipsEn.inl"
	};

	TMap<uint32, const char*> Sort(TConstArrayView<FMouth> List)
	{
		TMap<uint32, const char*> Made;
		for (const FMouth& Mouth : List)
		{
			Made.Add(Mouth.Id, Mouth.Open);
		}
		return Made;
	}
}

const char* RdtLips::Find(uint32 Id)
{
	static const TMap<uint32, const char*> Known = Sort(Mouths), Other = Sort(EnglishMouths);
	return (RdtWords::IsEnglish() ? Other : Known).FindRef(Id);
}

int32 RdtLips::Count()
{
	return UE_ARRAY_COUNT(Mouths);
}
