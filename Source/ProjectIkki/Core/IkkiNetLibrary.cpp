#include "Core/IkkiNetLibrary.h"

#include "GameFramework/Pawn.h"

bool IkkiNet::IsLocallySimulated(const AActor* Actor)
{
	const APawn* Pawn = Cast<APawn>(Actor);
	return Pawn && Pawn->IsLocallyControlled();
}
