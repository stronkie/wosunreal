// Stronkie Soft Unreal Kit - module.
// Created By Mark Stronks, Stronkie Soft (c) 2026
#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

STRONKIEKIT_API DECLARE_LOG_CATEGORY_EXTERN(LogStronkie, Log, All);

/** Kit version - raise it (and add a line to CHANGELOG.md) when the kit changes. */
#define STRONKIE_KIT_VERSION TEXT("1.7")

class FStronkieKitModule : public IModuleInterface
{
};
