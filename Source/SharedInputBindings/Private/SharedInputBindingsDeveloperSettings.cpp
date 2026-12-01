// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedInputBindingsDeveloperSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedInputBindingsDeveloperSettings)

USharedInputBindingsDeveloperSettings::USharedInputBindingsDeveloperSettings()
{
	// Axes drive look and movement; binding one to a button action makes no sense.
	GlobalBlockedKeys = {
		EKeys::MouseX,
		EKeys::MouseY,
		EKeys::Mouse2D,
		EKeys::Gamepad_LeftX,
		EKeys::Gamepad_LeftY,
		EKeys::Gamepad_Left2D,
		EKeys::Gamepad_RightX,
		EKeys::Gamepad_RightY,
		EKeys::Gamepad_Right2D
	};
}

TArray<FName> USharedInputBindingsDeveloperSettings::GetCategoryIds()
{
	TArray<FName> Ids;
	for (const FSharedInputBindingCategory& Category : GetDefault<USharedInputBindingsDeveloperSettings>()->Categories)
	{
		Ids.Add(Category.Id);
	}
	return Ids;
}

int32 USharedInputBindingsDeveloperSettings::FindCategoryIndex(FName CategoryId) const
{
	return Categories.IndexOfByPredicate([CategoryId](const FSharedInputBindingCategory& Category)
	{
		return Category.Id == CategoryId;
	});
}

int32 USharedInputBindingsDeveloperSettings::GetMaxSlots(ESharedInputBindingDevice Device) const
{
	return Device == ESharedInputBindingDevice::Gamepad ? MaxGamepadSlots : MaxKeyboardMouseSlots;
}
