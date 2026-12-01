// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedInputBindingsLibrary.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/PlayerController.h"
#include "SharedInputBindingsUserSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedInputBindingsLibrary)

USharedInputBindingsUserSettings* USharedInputBindingsLibrary::GetSharedInputBindingsUserSettings(const APlayerController* PlayerController)
{
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	const UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	return InputSubsystem ? InputSubsystem->GetUserSettings<USharedInputBindingsUserSettings>() : nullptr;
}

ESharedInputBindingDevice USharedInputBindingsLibrary::GetDeviceForKey(const FKey& Key)
{
	return USharedInputBindingsUserSettings::GetDeviceForKey(Key);
}

TArray<FString> USharedInputBindingsLibrary::GetKeyProfileIds(const USharedInputBindingsUserSettings* UserSettings)
{
	TArray<FString> ProfileIds;
	if (UserSettings)
	{
		UserSettings->GetAllAvailableKeyProfiles().GetKeys(ProfileIds);
	}
	return ProfileIds;
}
