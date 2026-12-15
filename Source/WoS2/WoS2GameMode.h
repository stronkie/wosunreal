// World of Stronkie 2 - the game itself.
// Right now it is the Stronkie Kit test (the village with coins). The World of Stronkie 2
// game is built on top of this, step by step - the kit gives intro, title screen, music,
// input, DEV menu (CTRL + ALT + D), saves, hi-scores and medals.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "Game/StronkieGameModes.h"
#include "WoS2GameMode.generated.h"

UCLASS()
class WOS2_API AWoS2GameMode : public AStronkiePlayGameMode
{
	GENERATED_BODY()

public:
	AWoS2GameMode();
};
