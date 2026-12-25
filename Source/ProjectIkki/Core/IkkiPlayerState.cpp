#include "Core/IkkiPlayerState.h"

#include "Net/UnrealNetwork.h"

void AIkkiPlayerState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(AIkkiPlayerState, Formation);
}

void AIkkiPlayerState::SetFormation(const FIkkiFormationMembership& NewFormation)
{
	Formation = NewFormation;
	ForceNetUpdate(); // Sinon l'état d'un joueur ne part qu'environ une fois par seconde.
}

void AIkkiPlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (AIkkiPlayerState* Copy = Cast<AIkkiPlayerState>(PlayerState))
	{
		Copy->Formation = Formation;
	}
}
