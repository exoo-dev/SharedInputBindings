// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "SharedInputBindingsTypes.h"
#include "SharedInputBindingsLibrary.generated.h"

class APlayerController;
class USharedInputBindingsUserSettings;

/**
 * Blueprint access to the remapping settings. Profiles are created, activated and read with the
 * engine's own Enhanced Input user settings nodes.
 */
UCLASS()
class SHAREDINPUTBINDINGS_API USharedInputBindingsLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** The player's remapping settings, or null when Enhanced Input uses another User Settings Class. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings")
	static USharedInputBindingsUserSettings* GetSharedInputBindingsUserSettings(const APlayerController* PlayerController);

	/** Device family of a key, e.g. to pick the device slot for a key captured by a "press a key" widget. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings")
	static ESharedInputBindingDevice GetDeviceForKey(const FKey& Key);

	/** Ids of every key profile, saved or created this session. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings|Profiles")
	static TArray<FString> GetKeyProfileIds(const USharedInputBindingsUserSettings* UserSettings);
};
