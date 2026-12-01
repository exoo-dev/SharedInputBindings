// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedInputBindingsUserSettings.h"

#include "EnhancedActionKeyMapping.h"
#include "GameFramework/InputSettings.h"
#include "InputAction.h"
#include "SharedInputBindingsDeveloperSettings.h"
#include "SharedInputBindingsLog.h"
#include "SharedPlayerMappableKeySettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedInputBindingsUserSettings)

namespace SharedInputBindingsUserSettingsPrivate
{
	bool IsSlotIndexInRange(int32 SlotIndex)
	{
		return SlotIndex >= 0 && SlotIndex < static_cast<int32>(EPlayerMappableKeySlot::Unspecified);
	}

	/** Uncategorised actions sort after every category, unknown categories just before them. */
	constexpr int32 UnknownCategoryRank = MAX_int32 - 1;
	constexpr int32 NoCategoryRank = MAX_int32;
}

ESharedInputBindingDevice USharedInputBindingsUserSettings::GetDeviceForKey(const FKey& Key)
{
	return Key.IsGamepadKey() ? ESharedInputBindingDevice::Gamepad : ESharedInputBindingDevice::KeyboardMouse;
}

FName USharedInputBindingsUserSettings::GetHardwareDeviceId(ESharedInputBindingDevice Device)
{
	return Device == ESharedInputBindingDevice::Gamepad
		? FHardwareDeviceIdentifier::DefaultGamepad.HardwareDeviceIdentifier
		: FHardwareDeviceIdentifier::DefaultKeyboardAndMouse.HardwareDeviceIdentifier;
}

bool USharedInputBindingsUserSettings::TryGetDevice(FName HardwareDeviceId, ESharedInputBindingDevice& OutDevice)
{
	if (HardwareDeviceId == GetHardwareDeviceId(ESharedInputBindingDevice::Gamepad))
	{
		OutDevice = ESharedInputBindingDevice::Gamepad;
		return true;
	}
	if (HardwareDeviceId == GetHardwareDeviceId(ESharedInputBindingDevice::KeyboardMouse))
	{
		OutDevice = ESharedInputBindingDevice::KeyboardMouse;
		return true;
	}
	return false;
}

FHardwareDeviceIdentifier USharedInputBindingsUserSettings::DetermineHardwareDeviceForActionMapping(
	const FEnhancedActionKeyMapping& ActionMapping, const UInputMappingContext* IMC) const
{
	return ActionMapping.Key.IsGamepadKey()
		? FHardwareDeviceIdentifier::DefaultGamepad
		: FHardwareDeviceIdentifier::DefaultKeyboardAndMouse;
}

void USharedInputBindingsUserSettings::OnKeyMappingRegisteredToProfile(UEnhancedPlayerMappableKeyProfile* Profile,
	FPlayerKeyMapping& RegisteredMapping, const FEnhancedActionKeyMapping& SourceMapping)
{
	Super::OnKeyMappingRegisteredToProfile(Profile, RegisteredMapping, SourceMapping);

	const USharedPlayerMappableKeySettings* KeySettings = Cast<USharedPlayerMappableKeySettings>(SourceMapping.GetPlayerMappableKeySettings());
	if (Profile && KeySettings)
	{
		KeySettingsByProfileAndMapping.Add(TPair<FString, FName>(Profile->GetProfileIdString(), RegisteredMapping.GetMappingName()),
			TWeakObjectPtr<const USharedPlayerMappableKeySettings>(KeySettings));
	}
}

void USharedInputBindingsUserSettings::OnKeyMappingUpdated(FPlayerKeyMapping* ChangedMapping, const FMapPlayerKeyArgs& InArgs, const bool bIsBeingUnmapped)
{
	Super::OnKeyMappingUpdated(ChangedMapping, InArgs, bIsBeingUnmapped);

	// Changes made outside a map, clear or reset have no operation end to report them at.
	if (BindingsOperationDepth > 0)
	{
		bHasPendingBindingsChange = true;
	}
}

USharedInputBindingsUserSettings::FBindingsOperationScope::FBindingsOperationScope(USharedInputBindingsUserSettings& InSettings)
	: Settings(InSettings)
{
	++Settings.BindingsOperationDepth;
}

USharedInputBindingsUserSettings::FBindingsOperationScope::~FBindingsOperationScope()
{
	if (--Settings.BindingsOperationDepth == 0 && Settings.bHasPendingBindingsChange)
	{
		Settings.bHasPendingBindingsChange = false;
		Settings.OnBindingsChanged.Broadcast();
	}
}

UEnhancedPlayerMappableKeyProfile* USharedInputBindingsUserSettings::ResolveProfile(const FString& ProfileId) const
{
	return !ProfileId.IsEmpty() ? GetKeyProfileWithId(ProfileId) : GetActiveKeyProfile();
}

const USharedPlayerMappableKeySettings* USharedInputBindingsUserSettings::GetKeySettings(FName MappingName, const FString& ProfileId) const
{
	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(ProfileId);
	const FString& ResolvedProfileId = Profile ? Profile->GetProfileIdString() : ProfileId;
	if (const TWeakObjectPtr<const USharedPlayerMappableKeySettings>* Found =
		KeySettingsByProfileAndMapping.Find(TPair<FString, FName>(ResolvedProfileId, MappingName)))
	{
		if (const USharedPlayerMappableKeySettings* KeySettings = Found->Get())
		{
			return KeySettings;
		}
	}

	// Not registered yet (restored from a save before its mapping context was registered): use the
	// action's own settings, read from the target profile's row. The engine's FindInputActionForMapping
	// would search the active profile instead.
	const FKeyMappingRow* Row = Profile ? Profile->FindKeyMappingRow(MappingName) : nullptr;
	if (!Row)
	{
		return nullptr;
	}
	for (const FPlayerKeyMapping& Mapping : Row->Mappings)
	{
		if (const UInputAction* Action = Mapping.GetAssociatedInputAction())
		{
			return Cast<USharedPlayerMappableKeySettings>(Action->GetPlayerMappableKeySettings());
		}
	}
	return nullptr;
}

FText USharedInputBindingsUserSettings::GetMappingDisplayName(FName MappingName, const FString& ProfileId) const
{
	if (const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(MappingName, ProfileId);
		KeySettings && !KeySettings->DisplayName.IsEmpty())
	{
		return KeySettings->DisplayName;
	}

	// Actions using another key settings class: the engine copies their display name onto each mapping.
	if (const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(ProfileId))
	{
		if (const FKeyMappingRow* Row = Profile->FindKeyMappingRow(MappingName))
		{
			for (const FPlayerKeyMapping& Mapping : Row->Mappings)
			{
				if (!Mapping.GetDisplayName().IsEmpty())
				{
					return Mapping.GetDisplayName();
				}
			}
		}
	}

	return FText::FromName(MappingName);
}

USharedPlayerMappableKeySettings* USharedInputBindingsUserSettings::K2_GetKeySettings(FName MappingName, const FString& ProfileId) const
{
	// Blueprint cannot take a const object; every property it exposes is BlueprintReadOnly.
	return const_cast<USharedPlayerMappableKeySettings*>(GetKeySettings(MappingName, ProfileId));
}

FName USharedInputBindingsUserSettings::GetConflictGroup(FName MappingName, const FString& ProfileId) const
{
	// None is the shared fallback group. Explicit group names are never None, so they stay separate from it.
	const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(MappingName, ProfileId);
	if (!KeySettings)
	{
		return NAME_None;
	}
	if (!KeySettings->ConflictGroup.IsNone())
	{
		return KeySettings->ConflictGroup;
	}
	return GetDefault<USharedInputBindingsDeveloperSettings>()->DefaultConflictScope == ESharedInputBindingConflictScope::Category
		? KeySettings->CategoryId
		: NAME_None;
}

ESharedInputBindingConflictPolicy USharedInputBindingsUserSettings::GetConflictPolicy(FName MappingName, const FString& ProfileId) const
{
	const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(MappingName, ProfileId);
	return KeySettings && KeySettings->bOverrideConflictPolicy
		? KeySettings->ConflictPolicy
		: GetDefault<USharedInputBindingsDeveloperSettings>()->DefaultConflictPolicy;
}

FMapPlayerKeyArgs USharedInputBindingsUserSettings::MakeMapArgs(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex,
	const FKey& Key, const FString& ProfileId)
{
	FMapPlayerKeyArgs Args;
	Args.MappingName = MappingName;
	Args.Slot = SharedInputBindingsUserSettingsPrivate::IsSlotIndexInRange(SlotIndex)
		? static_cast<EPlayerMappableKeySlot>(SlotIndex)
		: EPlayerMappableKeySlot::Unspecified;
	Args.NewKey = Key;
	Args.HardwareDeviceId = GetHardwareDeviceId(Device);
	Args.ProfileIdString = ProfileId;
	// Second keyboard slots and gamepad slots are often not authored in the mapping context.
	Args.bCreateMatchingSlotIfNeeded = true;
	return Args;
}

bool USharedInputBindingsUserSettings::IsKeyInSlot(const FMapPlayerKeyArgs& InArgs) const
{
	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(InArgs.ProfileIdString);
	const FPlayerKeyMapping* Mapping = Profile ? Profile->FindKeyMapping(InArgs) : nullptr;
	return Mapping && Mapping->GetCurrentKey() == InArgs.NewKey;
}

bool USharedInputBindingsUserSettings::ValidateMapping(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& OutFailureReasons,
	TArray<FName>& OutConflictingMappings, int32& OutMovedFromSlotIndex) const
{
	OutMovedFromSlotIndex = INDEX_NONE;
	FGameplayTagContainer Failures;

	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(InArgs.ProfileIdString);
	if (!Profile)
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_UnknownProfile);
		return false;
	}

	const FKeyMappingRow* Row = Profile->FindKeyMappingRow(InArgs.MappingName);
	if (!Row)
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_UnknownMapping);
		return false;
	}

	const USharedInputBindingsDeveloperSettings* ProjectSettings = GetDefault<USharedInputBindingsDeveloperSettings>();
	const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(InArgs.MappingName, InArgs.ProfileIdString);
	const FKey& Key = InArgs.NewKey;

	const ESharedInputBindingDevice KeyDevice = GetDeviceForKey(Key);
	ESharedInputBindingDevice SlotDevice = KeyDevice;
	if (!TryGetDevice(InArgs.HardwareDeviceId, SlotDevice))
	{
		Failures.AddTag(SharedInputBindingsTags::Failure_UnknownDevice);
	}
	else if (KeyDevice != SlotDevice)
	{
		Failures.AddTag(SharedInputBindingsTags::Failure_WrongDevice);
	}

	// The engine silently writes nothing when the slot is missing and cannot be created (it copies an
	// existing mapping of the row), so reject that here before Replace clears any other action.
	const bool bSlotExists = Profile->FindKeyMapping(InArgs) != nullptr;
	const bool bSlotCanBeCreated = InArgs.bCreateMatchingSlotIfNeeded && Row->Mappings.Num() > 0;
	if (static_cast<int32>(InArgs.Slot) >= ProjectSettings->GetMaxSlots(SlotDevice) || (!bSlotExists && !bSlotCanBeCreated))
	{
		Failures.AddTag(SharedInputBindingsTags::Failure_InvalidSlot);
	}

	if (KeySettings && !KeySettings->IsRemappingAllowed(SlotDevice))
	{
		Failures.AddTag(SharedInputBindingsTags::Failure_RemappingDisabled);
	}

	if (ProjectSettings->GlobalBlockedKeys.Contains(Key) || (KeySettings && KeySettings->BlockedKeys.Contains(Key)))
	{
		Failures.AddTag(SharedInputBindingsTags::Failure_KeyBlocked);
	}

	if (KeySettings && KeySettings->AllowedKeys.Num() > 0 && !KeySettings->AllowedKeys.Contains(Key))
	{
		Failures.AddTag(SharedInputBindingsTags::Failure_KeyNotAllowed);
	}

	for (const FPlayerKeyMapping& Mapping : Row->Mappings)
	{
		const bool bIsTargetSlot = Mapping.GetSlot() == InArgs.Slot
			&& Mapping.GetHardwareDeviceId().HardwareDeviceIdentifier == InArgs.HardwareDeviceId;
		if (bIsTargetSlot || Mapping.GetCurrentKey() != Key)
		{
			continue;
		}

		if (ProjectSettings->SameActionKeyPolicy == ESharedSameActionKeyPolicy::Reject)
		{
			Failures.AddTag(SharedInputBindingsTags::Failure_DuplicateInAction);
			break;
		}

		// Sharing the action does not make the other slot changeable: older saves can hold the key on a protected device.
		if (IsSlotProtected(InArgs.MappingName, Mapping, InArgs.ProfileIdString))
		{
			Failures.AddTag(SharedInputBindingsTags::Failure_ProtectedConflict);
			OutMovedFromSlotIndex = INDEX_NONE;
			break;
		}

		const int32 SlotIndex = static_cast<int32>(Mapping.GetSlot());
		OutMovedFromSlotIndex = OutMovedFromSlotIndex == INDEX_NONE ? SlotIndex : FMath::Min(OutMovedFromSlotIndex, SlotIndex);
	}

	OutConflictingMappings.Append(FindConflictingMappings(*Profile, InArgs.MappingName, Key));

	OutFailureReasons.AppendTags(Failures);
	return Failures.IsEmpty();
}

TArray<FName> USharedInputBindingsUserSettings::FindConflictingMappings(const UEnhancedPlayerMappableKeyProfile& Profile, FName MappingName,
	const FKey& Key) const
{
	TArray<FName> MappingsUsingKey;
	Profile.GetMappingNamesForKey(Key, MappingsUsingKey);

	const FString& ProfileId = Profile.GetProfileIdString();
	TArray<FName> Conflicts;
	const FName ConflictGroup = GetConflictGroup(MappingName, ProfileId);
	for (const FName& OtherMapping : MappingsUsingKey)
	{
		if (OtherMapping != MappingName && GetConflictGroup(OtherMapping, ProfileId) == ConflictGroup)
		{
			Conflicts.Add(OtherMapping);
		}
	}
	return Conflicts;
}

void USharedInputBindingsUserSettings::UnMapPlayerKey(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason)
{
	const FBindingsOperationScope OperationScope(*this);

	if (!CanChangeSlot(InArgs, FailureReason))
	{
		return;
	}

	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(InArgs.ProfileIdString);
	const FPlayerKeyMapping* Mapping = Profile ? Profile->FindKeyMapping(InArgs) : nullptr;
	if (Mapping && Mapping->GetDefaultKey().IsValid() && Mapping->GetCurrentKey() != Mapping->GetDefaultKey())
	{
		// Copied: clearing other slots edits the profile this mapping lives in.
		const FKey DefaultKey = Mapping->GetDefaultKey();

		TArray<FName> MappingsToClear;
		if (GetConflictPolicy(InArgs.MappingName, InArgs.ProfileIdString) != ESharedInputBindingConflictPolicy::Allow)
		{
			MappingsToClear = FindConflictingMappings(*Profile, InArgs.MappingName, DefaultKey);
		}
		// Reset restores ownership of the default key regardless of the normal reassignment policy.
		// The target does not hold it yet, so only the action's other slots can be cleared here.
		MappingsToClear.Add(InArgs.MappingName);

		// Check every affected slot before clearing any key.
		FName ProtectedMapping;
		if (HasProtectedSlotWithKey(*Profile, MappingsToClear, DefaultKey, &ProtectedMapping))
		{
			UE_LOG(LogSharedInputBindings, Warning, TEXT("Reset of '%s' rejected: its default key '%s' is held by '%s', which cannot be remapped."),
				*InArgs.MappingName.ToString(), *DefaultKey.ToString(), *ProtectedMapping.ToString());
			FailureReason.AddTag(SharedInputBindingsTags::Failure_ProtectedConflict);
			return;
		}

		ClearKeyFromMappings(MappingsToClear, DefaultKey, InArgs.ProfileIdString);
	}

	Super::UnMapPlayerKey(InArgs, FailureReason);
}

void USharedInputBindingsUserSettings::ResetAllPlayerKeysInRow(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason)
{
	const FBindingsOperationScope OperationScope(*this);

	ESharedInputBindingDevice Device;
	if (!TryGetDevice(InArgs.HardwareDeviceId, Device))
	{
		FailureReason.AddTag(SharedInputBindingsTags::Failure_UnknownDevice);
		return;
	}

	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(InArgs.ProfileIdString);
	if (!Profile)
	{
		FailureReason.AddTag(SharedInputBindingsTags::Failure_UnknownProfile);
		return;
	}

	const FKeyMappingRow* Row = Profile->FindKeyMappingRow(InArgs.MappingName);
	if (!Row)
	{
		FailureReason.AddTag(SharedInputBindingsTags::Failure_UnknownMapping);
		return;
	}

	// Collected first: resetting a slot edits the row being iterated.
	TArray<FMapPlayerKeyArgs> SlotsToReset;
	for (const FPlayerKeyMapping& Mapping : Row->Mappings)
	{
		if (Mapping.GetHardwareDeviceId().HardwareDeviceIdentifier == InArgs.HardwareDeviceId)
		{
			FMapPlayerKeyArgs& Args = SlotsToReset.Add_GetRef(InArgs);
			Args.Slot = Mapping.GetSlot();
		}
	}

	for (const FMapPlayerKeyArgs& Args : SlotsToReset)
	{
		UnMapPlayerKey(Args, FailureReason);
	}
}

void USharedInputBindingsUserSettings::MapPlayerKey(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& FailureReason)
{
	const FBindingsOperationScope OperationScope(*this);

	// Plain Enhanced Input calls often name no device. The engine finds slots by device, so the key's
	// own device is filled in; validation and the engine then target the same slot.
	FMapPlayerKeyArgs Args = InArgs;
	if (Args.HardwareDeviceId.IsNone() && Args.NewKey.IsValid())
	{
		Args.HardwareDeviceId = GetHardwareDeviceId(GetDeviceForKey(Args.NewKey));
	}

	if (!Args.NewKey.IsValid())
	{
		// Clearing has no key to infer a device from.
		if (!CanChangeSlot(Args, FailureReason))
		{
			return;
		}

		Super::MapPlayerKey(Args, FailureReason);
		return;
	}

	if (IsKeyInSlot(Args))
	{
		return;
	}

	TArray<FName> ConflictingMappings;
	int32 MovedFromSlotIndex = INDEX_NONE;
	if (!ValidateMapping(Args, FailureReason, ConflictingMappings, MovedFromSlotIndex))
	{
		return;
	}

	// Every rule is checked before any slot is cleared, so a rejected binding changes nothing.
	TArray<FName> MappingsToClear;
	if (ConflictingMappings.Num() > 0)
	{
		switch (GetConflictPolicy(Args.MappingName, Args.ProfileIdString))
		{
		case ESharedInputBindingConflictPolicy::Block:
			FailureReason.AddTag(SharedInputBindingsTags::Failure_Conflict);
			return;
		case ESharedInputBindingConflictPolicy::Replace:
			if (const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(Args.ProfileIdString);
				Profile && HasProtectedSlotWithKey(*Profile, ConflictingMappings, Args.NewKey))
			{
				FailureReason.AddTag(SharedInputBindingsTags::Failure_ProtectedConflict);
				return;
			}
			MappingsToClear = ConflictingMappings;
			break;
		case ESharedInputBindingConflictPolicy::Allow:
			break;
		}
	}
	if (MovedFromSlotIndex != INDEX_NONE)
	{
		// The target slot does not hold the key, so only the slots it moves from are cleared.
		MappingsToClear.Add(Args.MappingName);
	}

	const bool bHadPendingBindingsChange = bHasPendingBindingsChange;
	TArray<FMapPlayerKeyArgs> ClearedSlots;
	ClearKeyFromMappings(MappingsToClear, Args.NewKey, Args.ProfileIdString, &ClearedSlots);

	Super::MapPlayerKey(Args, FailureReason);

	if (!IsKeyInSlot(Args))
	{
		// The engine refused after other slots gave up the key: they get it back, and nothing changed.
		for (const FMapPlayerKeyArgs& ClearedSlot : ClearedSlots)
		{
			FGameplayTagContainer IgnoredFailures;
			Super::MapPlayerKey(ClearedSlot, IgnoredFailures);
		}
		bHasPendingBindingsChange = bHadPendingBindingsChange;
	}
}

void USharedInputBindingsUserSettings::ClearKeyFromMappings(const TArray<FName>& MappingNames, const FKey& Key, const FString& ProfileId,
	TArray<FMapPlayerKeyArgs>* OutClearedSlots)
{
	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(ProfileId);
	if (!Profile)
	{
		return;
	}

	for (const FName& MappingName : MappingNames)
	{
		const FKeyMappingRow* Row = Profile->FindKeyMappingRow(MappingName);
		if (!Row)
		{
			continue;
		}

		// Collected first: mapping a key edits the row being iterated.
		TArray<FMapPlayerKeyArgs> SlotsToClear;
		for (const FPlayerKeyMapping& Mapping : Row->Mappings)
		{
			if (Mapping.GetCurrentKey() == Key && !IsSlotProtected(MappingName, Mapping, ProfileId))
			{
				FMapPlayerKeyArgs& Args = SlotsToClear.AddDefaulted_GetRef();
				Args.MappingName = MappingName;
				Args.Slot = Mapping.GetSlot();
				Args.HardwareDeviceId = Mapping.GetHardwareDeviceId().HardwareDeviceIdentifier;
				Args.NewKey = EKeys::Invalid;
				Args.ProfileIdString = ProfileId;
				Args.bCreateMatchingSlotIfNeeded = false;
			}
		}

		for (const FMapPlayerKeyArgs& Args : SlotsToClear)
		{
			FGameplayTagContainer IgnoredFailures;
			Super::MapPlayerKey(Args, IgnoredFailures);

			if (OutClearedSlots)
			{
				OutClearedSlots->Add_GetRef(Args).NewKey = Key;
			}
		}
	}
}

bool USharedInputBindingsUserSettings::IsSlotProtected(FName MappingName, const FPlayerKeyMapping& Mapping, const FString& ProfileId) const
{
	const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(MappingName, ProfileId);
	if (!KeySettings)
	{
		return false;
	}

	// Slots from older saves may carry no device; the key then says which one it is.
	ESharedInputBindingDevice Device = GetDeviceForKey(Mapping.GetCurrentKey());
	TryGetDevice(Mapping.GetHardwareDeviceId().HardwareDeviceIdentifier, Device);
	return !KeySettings->IsRemappingAllowed(Device);
}

bool USharedInputBindingsUserSettings::HasProtectedSlotWithKey(const UEnhancedPlayerMappableKeyProfile& Profile,
	const TArray<FName>& MappingNames, const FKey& Key, FName* OutProtectedMapping) const
{
	for (const FName& MappingName : MappingNames)
	{
		if (const FKeyMappingRow* Row = Profile.FindKeyMappingRow(MappingName))
		{
			for (const FPlayerKeyMapping& Mapping : Row->Mappings)
			{
				if (Mapping.GetCurrentKey() == Key && IsSlotProtected(MappingName, Mapping, Profile.GetProfileIdString()))
				{
					if (OutProtectedMapping)
					{
						*OutProtectedMapping = MappingName;
					}
					return true;
				}
			}
		}
	}
	return false;
}

bool USharedInputBindingsUserSettings::CanChangeSlot(const FMapPlayerKeyArgs& InArgs, FGameplayTagContainer& OutFailureReasons) const
{
	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(InArgs.ProfileIdString);
	if (!Profile)
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_UnknownProfile);
		return false;
	}

	if (!Profile->FindKeyMappingRow(InArgs.MappingName))
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_UnknownMapping);
		return false;
	}

	// Without a device the engine would match no slot and silently do nothing.
	ESharedInputBindingDevice Device;
	if (!TryGetDevice(InArgs.HardwareDeviceId, Device))
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_UnknownDevice);
		return false;
	}

	// Clearing and resetting never create a slot, so a missing one would be a silent no-op.
	if (!Profile->FindKeyMapping(InArgs))
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_InvalidSlot);
		return false;
	}

	const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(InArgs.MappingName, InArgs.ProfileIdString);
	if (KeySettings && !KeySettings->IsRemappingAllowed(Device))
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_RemappingDisabled);
		return false;
	}
	return true;
}

bool USharedInputBindingsUserSettings::CanMapKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex, FKey Key,
	FGameplayTagContainer& OutFailureReasons, TArray<FName>& OutConflictingMappings, int32& OutMovedFromSlotIndex, const FString& ProfileId) const
{
	OutFailureReasons.Reset();
	OutConflictingMappings.Reset();
	OutMovedFromSlotIndex = INDEX_NONE;

	const FMapPlayerKeyArgs Args = MakeMapArgs(MappingName, Device, SlotIndex, Key, ProfileId);
	if (!Key.IsValid())
	{
		// Same check as the clear path of MapPlayerKey.
		return CanChangeSlot(Args, OutFailureReasons);
	}

	if (IsKeyInSlot(Args))
	{
		return true;
	}

	bool bCanMap = ValidateMapping(Args, OutFailureReasons, OutConflictingMappings, OutMovedFromSlotIndex);
	if (OutConflictingMappings.Num() > 0)
	{
		switch (GetConflictPolicy(MappingName, ProfileId))
		{
		case ESharedInputBindingConflictPolicy::Block:
			OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_Conflict);
			bCanMap = false;
			break;
		case ESharedInputBindingConflictPolicy::Allow:
			// Nobody loses the key, so there is nothing to report.
			OutConflictingMappings.Reset();
			break;
		case ESharedInputBindingConflictPolicy::Replace:
			if (const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(ProfileId);
				Profile && HasProtectedSlotWithKey(*Profile, OutConflictingMappings, Key))
			{
				OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_ProtectedConflict);
				bCanMap = false;
			}
			break;
		}
	}
	return bCanMap;
}

bool USharedInputBindingsUserSettings::MapKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex, FKey Key,
	FGameplayTagContainer& OutFailureReasons, const FString& ProfileId)
{
	OutFailureReasons.Reset();
	MapPlayerKey(MakeMapArgs(MappingName, Device, SlotIndex, Key, ProfileId), OutFailureReasons);
	return OutFailureReasons.IsEmpty();
}

bool USharedInputBindingsUserSettings::ClearKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex,
	FGameplayTagContainer& OutFailureReasons, const FString& ProfileId)
{
	OutFailureReasons.Reset();
	if (!SharedInputBindingsUserSettingsPrivate::IsSlotIndexInRange(SlotIndex))
	{
		OutFailureReasons.AddTag(SharedInputBindingsTags::Failure_InvalidSlot);
		return false;
	}

	FMapPlayerKeyArgs Args = MakeMapArgs(MappingName, Device, SlotIndex, EKeys::Invalid, ProfileId);
	Args.bCreateMatchingSlotIfNeeded = false;
	MapPlayerKey(Args, OutFailureReasons);
	return OutFailureReasons.IsEmpty();
}

bool USharedInputBindingsUserSettings::ResetKeys(FName MappingName, ESharedInputBindingDevice Device, FGameplayTagContainer& OutFailureReasons,
	const FString& ProfileId)
{
	OutFailureReasons.Reset();
	ResetAllPlayerKeysInRow(MakeMapArgs(MappingName, Device, 0, EKeys::Invalid, ProfileId), OutFailureReasons);
	return OutFailureReasons.IsEmpty();
}

FKey USharedInputBindingsUserSettings::GetMappedKey(FName MappingName, ESharedInputBindingDevice Device, int32 SlotIndex,
	const FString& ProfileId) const
{
	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(ProfileId);
	if (!Profile || !SharedInputBindingsUserSettingsPrivate::IsSlotIndexInRange(SlotIndex))
	{
		return EKeys::Invalid;
	}

	const FPlayerKeyMapping* Mapping = Profile->FindKeyMapping(MakeMapArgs(MappingName, Device, SlotIndex, EKeys::Invalid, ProfileId));
	return Mapping ? Mapping->GetCurrentKey() : EKeys::Invalid;
}

TArray<FSharedInputBindingCategoryView> USharedInputBindingsUserSettings::GetBindingsForDisplay(const FString& ProfileId) const
{
	TArray<FSharedInputBindingCategoryView> Views;

	const UEnhancedPlayerMappableKeyProfile* Profile = ResolveProfile(ProfileId);
	if (!Profile)
	{
		return Views;
	}

	const USharedInputBindingsDeveloperSettings* ProjectSettings = GetDefault<USharedInputBindingsDeveloperSettings>();

	struct FEntry
	{
		FName MappingName;
		FName CategoryId;
		int32 CategoryRank = 0;
		int32 SortOrder = 0;
		FText DisplayName;
	};

	TArray<FEntry> Entries;
	for (const TPair<FName, FKeyMappingRow>& Pair : Profile->GetPlayerMappingRows())
	{
		if (Pair.Value.Mappings.IsEmpty())
		{
			continue;
		}

		const USharedPlayerMappableKeySettings* KeySettings = GetKeySettings(Pair.Key, Profile->GetProfileIdString());

		FEntry& Entry = Entries.AddDefaulted_GetRef();
		Entry.MappingName = Pair.Key;
		Entry.CategoryId = KeySettings ? KeySettings->CategoryId : NAME_None;
		Entry.SortOrder = KeySettings ? KeySettings->SortOrder : 0;
		Entry.DisplayName = Pair.Value.Mappings.FindArbitraryElement()->GetDisplayName();

		const int32 CategoryIndex = ProjectSettings->FindCategoryIndex(Entry.CategoryId);
		if (CategoryIndex != INDEX_NONE)
		{
			Entry.CategoryRank = ProjectSettings->Categories[CategoryIndex].SortOrder;
		}
		else
		{
			Entry.CategoryRank = Entry.CategoryId.IsNone()
				? SharedInputBindingsUserSettingsPrivate::NoCategoryRank
				: SharedInputBindingsUserSettingsPrivate::UnknownCategoryRank;
		}
	}

	Entries.Sort([](const FEntry& A, const FEntry& B)
	{
		if (A.CategoryRank != B.CategoryRank)
		{
			return A.CategoryRank < B.CategoryRank;
		}
		if (A.CategoryId != B.CategoryId)
		{
			return A.CategoryId.LexicalLess(B.CategoryId);
		}
		if (A.SortOrder != B.SortOrder)
		{
			return A.SortOrder < B.SortOrder;
		}
		return A.DisplayName.CompareTo(B.DisplayName) < 0;
	});

	for (const FEntry& Entry : Entries)
	{
		if (Views.IsEmpty() || Views.Last().CategoryId != Entry.CategoryId)
		{
			FSharedInputBindingCategoryView& View = Views.AddDefaulted_GetRef();
			View.CategoryId = Entry.CategoryId;

			const int32 CategoryIndex = ProjectSettings->FindCategoryIndex(Entry.CategoryId);
			if (CategoryIndex != INDEX_NONE)
			{
				View.DisplayName = ProjectSettings->Categories[CategoryIndex].DisplayName;
			}
		}
		Views.Last().MappingNames.Add(Entry.MappingName);
	}

	return Views;
}

void USharedInputBindingsUserSettings::SetInputScalar(FName Key, float Value)
{
	InputScalars.Add(Key, Value);
}

float USharedInputBindingsUserSettings::GetInputScalar(FName Key, float DefaultValue) const
{
	const float* Value = InputScalars.Find(Key);
	return Value ? *Value : DefaultValue;
}

void USharedInputBindingsUserSettings::SetInputFlag(FName Key, bool bValue)
{
	InputFlags.Add(Key, bValue);
}

bool USharedInputBindingsUserSettings::GetInputFlag(FName Key, bool bDefaultValue) const
{
	const bool* bValue = InputFlags.Find(Key);
	return bValue ? *bValue : bDefaultValue;
}
