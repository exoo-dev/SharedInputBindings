// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "SharedInputBindingsTypes.h"
#include "SharedInputBindingsDeveloperSettings.generated.h"

/**
 * Project-wide remapping rules (Project Settings > Plugins > Shared Input Bindings).
 *
 * Takes effect once USharedInputBindingsUserSettings is set as Enhanced Input's User Settings Class.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Shared Input Bindings"))
class SHAREDINPUTBINDINGS_API USharedInputBindingsDeveloperSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	USharedInputBindingsDeveloperSettings();

	/** Groups this under the "Plugins" section of Project Settings. */
	virtual FName GetCategoryName() const override { return TEXT("Plugins"); }

	/** Binding slots per action for keyboard and mouse. */
	UPROPERTY(EditAnywhere, Config, Category = "Slots", meta = (ClampMin = 1, ClampMax = 7))
	int32 MaxKeyboardMouseSlots = 2;

	/** Binding slots per action for gamepad. */
	UPROPERTY(EditAnywhere, Config, Category = "Slots", meta = (ClampMin = 1, ClampMax = 7))
	int32 MaxGamepadSlots = 1;

	/** Keys no action can be remapped to. Defaults to mouse and stick axes. */
	UPROPERTY(EditAnywhere, Config, Category = "Rules")
	TArray<FKey> GlobalBlockedKeys;

	/**
	 * Conflict group for actions that set none. An explicit ConflictGroup always wins and never
	 * conflicts with the fallback group: Global means one shared group for unassigned actions only.
	 */
	UPROPERTY(EditAnywhere, Config, Category = "Rules")
	ESharedInputBindingConflictScope DefaultConflictScope = ESharedInputBindingConflictScope::Global;

	/** Used by actions that do not override their conflict policy. */
	UPROPERTY(EditAnywhere, Config, Category = "Rules")
	ESharedInputBindingConflictPolicy DefaultConflictPolicy = ESharedInputBindingConflictPolicy::Block;

	/**
	 * Assigning a key that another slot of the same action holds: reject it, or move the key to the target slot.
	 * Applies to normal reassignment only; resetting restores defaults with its own conflict handling.
	 */
	UPROPERTY(EditAnywhere, Config, Category = "Rules")
	ESharedSameActionKeyPolicy SameActionKeyPolicy = ESharedSameActionKeyPolicy::Reject;

	/** Remapping menu categories, referenced by each action's key settings. */
	UPROPERTY(EditAnywhere, Config, Category = "Display")
	TArray<FSharedInputBindingCategory> Categories;

	/** Category ids for the key settings dropdown. */
	UFUNCTION()
	static TArray<FName> GetCategoryIds();

	/** Index of the category in Categories, or INDEX_NONE. */
	int32 FindCategoryIndex(FName CategoryId) const;

	/** Slot limit for a device family. */
	int32 GetMaxSlots(ESharedInputBindingDevice Device) const;
};
