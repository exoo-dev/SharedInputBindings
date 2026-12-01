// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"
#include "PlayerMappableKeySettings.h"
#include "SharedInputBindingsTypes.h"
#include "SharedPlayerMappableKeySettings.generated.h"

/**
 * Per-action remapping rules and menu placement. Pick this class in an Input Action's
 * "Player Mappable Key Settings", or in a mapping context entry that overrides them.
 * Display Category is read-only here: it follows the Category Id's display name.
 */
UCLASS(BlueprintType, meta = (DisplayName = "Shared Player Mappable Key Settings"))
class SHAREDINPUTBINDINGS_API USharedPlayerMappableKeySettings : public UPlayerMappableKeySettings
{
	GENERATED_BODY()

public:
#if WITH_EDITOR
	//~ Begin UObject
	virtual void PostLoad() override;
	virtual bool CanEditChange(const FProperty* InProperty) const override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	//~ End UObject
#endif

	/** Remapping menu category. Also the conflict group when the project's Conflict Scope is Category. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings", meta = (GetOptions = "SharedInputBindings.SharedInputBindingsDeveloperSettings.GetCategoryIds"))
	FName CategoryId;

	/** Position inside the category, lower first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Settings")
	int32 SortOrder = 0;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bAllowKeyboardMouseRemapping = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	bool bAllowGamepadRemapping = true;

	/** If not empty, only these keys can be bound to this action. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	TArray<FKey> AllowedKeys;

	/** Keys this action cannot be bound to, on top of the global block list. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	TArray<FKey> BlockedKeys;

	/** Actions conflict only within the same group. None falls back to the project's Conflict Scope. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules")
	FName ConflictGroup;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (InlineEditConditionToggle))
	bool bOverrideConflictPolicy = false;

	/** Replaces the project's default conflict policy for this action. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Rules", meta = (EditCondition = "bOverrideConflictPolicy"))
	ESharedInputBindingConflictPolicy ConflictPolicy = ESharedInputBindingConflictPolicy::Block;

	/** Whether remapping is enabled for a device family. */
	bool IsRemappingAllowed(ESharedInputBindingDevice Device) const
	{
		return Device == ESharedInputBindingDevice::Gamepad ? bAllowGamepadRemapping : bAllowKeyboardMouseRemapping;
	}

private:
#if WITH_EDITOR
	/** Copies the Category Id's display name from project settings into Display Category. */
	void SyncDisplayCategory();
#endif
};
