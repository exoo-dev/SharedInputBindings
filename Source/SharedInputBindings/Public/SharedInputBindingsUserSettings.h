// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "SharedInputBindingsTypes.h"
#include "UserSettings/EnhancedInputUserSettings.h"
#include "SharedInputBindingsUserSettings.generated.h"

class USharedPlayerMappableKeySettings;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FSharedInputBindingsChanged);

/**
 * Enhanced Input user settings that enforce the project's remapping rules: separate keyboard/mouse
 * and gamepad slots, block and allow lists, and conflict policies.
 *
 * Set it as Project Settings > Enhanced Input > User Settings Class. Bindings are saved by the
 * engine's own save game; call SaveSettings or AsyncSaveSettings after remapping.
 *
 * Every helper takes an optional key profile id; empty means the active profile. Editing another
 * profile changes live input only once that profile is activated.
 */
UCLASS()
class SHAREDINPUTBINDINGS_API USharedInputBindingsUserSettings : public UEnhancedInputUserSettings
{
	GENERATED_BODY()

public:
	//~ Begin UEnhancedInputUserSettings
	/**
	 * Rejects bindings that break the rules, changing nothing. With no device given, the key's own device is used.
	 * Clearing a slot (an invalid key) needs an explicit device and an action that allows remapping.
	 * A key already in the target slot succeeds without changes.
	 */
	virtual void MapPlayerKey(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason) override;

	/**
	 * Restores the slot's default key on the given device, clearing that key from the action's other slots.
	 * Unless the action's conflict policy is Allow, also clears it from other actions in the same conflict group.
	 * Rejected if the target or any slot that must give up the key is protected. SameActionKeyPolicy does not apply.
	 */
	virtual void UnMapPlayerKey(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason) override;

	/** Resets every slot of the row on the given device only, through UnMapPlayerKey. */
	virtual void ResetAllPlayerKeysInRow(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason) override;
	//~ End UEnhancedInputUserSettings

	/**
	 * Checks a binding without applying it, with the same rules as MapKey. Returns false and fills OutFailureReasons
	 * if it would be rejected. OutConflictingMappings lists the actions that would lose the key under Replace, and
	 * OutMovedFromSlotIndex the slot of this action it would leave under MoveToTargetSlot, or -1.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Remapping")
	bool CanMapKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex, FKey Key, FGameplayTagContainer& OutFailureReasons,
		TArray<FName>& OutConflictingMappings, int32& OutMovedFromSlotIndex, const FString& ProfileId = TEXT("")) const;

	/**
	 * Binds Key to the action's slot on a device, creating the slot if it was not authored. Under Replace and
	 * MoveToTargetSlot, the slots giving up the key are cleared too. Returns true on success; otherwise
	 * OutFailureReasons says why and no slot changed. Call ApplySettings and a save afterwards.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Remapping", meta = (ReturnDisplayName = "Success"))
	bool MapKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex, FKey Key,
		FGameplayTagContainer& OutFailureReasons, const FString& ProfileId = TEXT(""));

	/** Leaves the slot unbound. Returns true on success; otherwise OutFailureReasons says why. */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Remapping", meta = (ReturnDisplayName = "Success"))
	bool ClearKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex,
		FGameplayTagContainer& OutFailureReasons, const FString& ProfileId = TEXT(""));

	/**
	 * Restores the authored default keys of every slot of the action on a device. Returns true when every
	 * slot was reset; slots that cannot be reset add their reasons to OutFailureReasons, the others still reset.
	 */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Remapping", meta = (ReturnDisplayName = "Success"))
	bool ResetKeys(FName MappingName, ESharedInputBindingDevice Device, FGameplayTagContainer& OutFailureReasons,
		const FString& ProfileId = TEXT(""));

	/** The key in a slot, or an invalid key when the slot is empty. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings|Remapping")
	FKey GetMappedKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex, const FString& ProfileId = TEXT("")) const;

	/** Remappable actions grouped by category, both in menu order. */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Remapping")
	TArray<FSharedInputBindingCategoryView> GetBindingsForDisplay(const FString& ProfileId = TEXT("")) const;

	/** The action's shared key settings in a profile, or null when it uses another settings class. */
	const USharedPlayerMappableKeySettings* GetKeySettings(FName MappingName, const FString& ProfileId = TEXT("")) const;

	/**
	 * The name to show for an action, e.g. in a conflict prompt. Uses the Shared key settings' display name,
	 * then the engine's display name for the row, then the mapping name itself.
	 */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings|Remapping")
	FText GetMappingDisplayName(FName MappingName, const FString& ProfileId = TEXT("")) const;

	/** Blueprint version of GetKeySettings. Every property is read-only in Blueprint. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings|Remapping", meta = (DisplayName = "Get Key Settings"))
	USharedPlayerMappableKeySettings* K2_GetKeySettings(FName MappingName, const FString& ProfileId = TEXT("")) const;

	/**
	 * Fired once after a map, clear or reset that changed any slot, when every affected action is updated: refresh every
	 * row from the settings. The engine's OnSettingsChanged fires for each changed slot instead.
	 */
	UPROPERTY(BlueprintAssignable, Transient, Category = "Shared Input Bindings")
	FSharedInputBindingsChanged OnBindingsChanged;

	/** Sets a live value read by the Shared Scalar input modifier, e.g. a sensitivity. Not saved: its owner restores it. */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Input Values")
	void SetInputScalar(FName Key, float Value);

	/** The value set for Key, or DefaultValue when none was set. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings|Input Values")
	float GetInputScalar(FName Key, float DefaultValue = 1.0f) const;

	/** Sets a live flag read by the Shared Inversion input modifier. Not saved: its owner restores it. */
	UFUNCTION(BlueprintCallable, Category = "SharedInputBindings|Input Values")
	void SetInputFlag(FName Key, bool bValue);

	/** The flag set for Key, or bDefaultValue when none was set. */
	UFUNCTION(BlueprintPure, Category = "SharedInputBindings|Input Values")
	bool GetInputFlag(FName Key, bool bDefaultValue = false) const;

	/** Device family of a key. */
	static ESharedInputBindingDevice GetDeviceForKey(const FKey& Key);

	/** The hardware device id Enhanced Input stores for a device family. */
	static FName GetHardwareDeviceId(ESharedInputBindingDevice Device);

	/** The device family of a hardware device id. False for no id or any other device. */
	static bool TryGetDevice(FName HardwareDeviceId, ESharedInputBindingDevice& OutDevice);

protected:
	//~ Begin UEnhancedInputUserSettings
	virtual void OnKeyMappingRegisteredToProfile(UEnhancedPlayerMappableKeyProfile* Profile, FPlayerKeyMapping& RegisteredMapping, const FEnhancedActionKeyMapping& SourceMapping) override;
	virtual void OnKeyMappingUpdated(FPlayerKeyMapping* ChangedMapping, const FMapPlayerKeyArgs& InArgs, const bool bIsBeingUnmapped) override;

	using Super::DetermineHardwareDeviceForActionMapping;

	/** Gamepad keys go to the gamepad device, every other key to keyboard and mouse, so each family numbers its own slots. */
	virtual FHardwareDeviceIdentifier DetermineHardwareDeviceForActionMapping(const FEnhancedActionKeyMapping& ActionMapping, const UInputMappingContext* IMC) const override;
	//~ End UEnhancedInputUserSettings

private:
	/** Broadcasts OnBindingsChanged when the outermost map, clear or reset ends, if it changed a slot. */
	struct FBindingsOperationScope
	{
		explicit FBindingsOperationScope(USharedInputBindingsUserSettings& InSettings);
		~FBindingsOperationScope();

		USharedInputBindingsUserSettings& Settings;
	};

	/** Builds the engine arguments for one action, device, slot and profile. */
	static FMapPlayerKeyArgs MakeMapArgs(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex, const FKey& Key, const FString& ProfileId);

	/** The profile with this id, or the active one when the id is empty. */
	UEnhancedPlayerMappableKeyProfile* ResolveProfile(const FString& ProfileId) const;

	/** True when the slot exists and already holds InArgs.NewKey. */
	bool IsKeyInSlot(const FMapPlayerKeyArgs& InArgs) const;

	/**
	 * Applies every rule except the conflict policy. Returns false if a rule is broken.
	 * OutConflictingMappings receives the other actions in the same conflict group using the key, and
	 * OutMovedFromSlotIndex the lowest other slot of this action the key would leave, or INDEX_NONE.
	 */
	bool ValidateMapping(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& OutFailureReasons, TArray<FName>& OutConflictingMappings,
		int32& OutMovedFromSlotIndex) const;

	ESharedInputBindingConflictPolicy GetConflictPolicy(FName MappingName, const FString& ProfileId) const;
	FName GetConflictGroup(FName MappingName, const FString& ProfileId) const;

	/** Other actions in MappingName's conflict group that currently use Key. */
	TArray<FName> FindConflictingMappings(const UEnhancedPlayerMappableKeyProfile& Profile, FName MappingName, const FKey& Key) const;

	/** Unbinds Key from every slot of the given actions, except protected slots. OutClearedSlots receives the arguments that bind it back. */
	void ClearKeyFromMappings(const TArray<FName>& MappingNames, const FKey& Key, const FString& ProfileId, TArray<FMapPlayerKeyArgs>* OutClearedSlots = nullptr);

	/** True when the slot's action has remapping disabled for the slot's device: nothing may change it. */
	bool IsSlotProtected(FName MappingName, const FPlayerKeyMapping& Mapping, const FString& ProfileId) const;

	/** True when any of the actions holds Key in a protected slot. OutProtectedMapping receives the first one. */
	bool HasProtectedSlotWithKey(const UEnhancedPlayerMappableKeyProfile& Profile, const TArray<FName>& MappingNames, const FKey& Key,
		FName* OutProtectedMapping = nullptr) const;

	/** Shared check for clearing and resetting: the device is known and the action allows remapping on it. */
	bool CanChangeSlot(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& OutFailureReasons) const;

	/**
	 * Settings captured at registration, per profile and mapping name: a mapping context can override an
	 * action's key settings for one profile. Weak, as the registered mapping contexts keep them alive.
	 */
	TMap<TPair<FString, FName>, TWeakObjectPtr<const USharedPlayerMappableKeySettings>> KeySettingsByProfileAndMapping;

	/** Nesting depth of FBindingsOperationScope: a reset runs one per slot inside its own. */
	int32 BindingsOperationDepth = 0;

	/** A slot changed during the current outermost operation. */
	bool bHasPendingBindingsChange = false;

	UPROPERTY(Transient)
	TMap<FName, float> InputScalars;

	UPROPERTY(Transient)
	TMap<FName, bool> InputFlags;
};
