// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedInputModifiers.h"

#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "EnhancedPlayerInput.h"
#include "GameFramework/PlayerController.h"
#include "SharedInputBindingsUserSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedInputModifiers)

namespace SharedInputModifiersPrivate
{
	/** The input user settings of the player that owns PlayerInput. */
	static const USharedInputBindingsUserSettings* GetUserSettings(const UEnhancedPlayerInput* PlayerInput)
	{
		const APlayerController* PlayerController = PlayerInput ? Cast<APlayerController>(PlayerInput->GetOuter()) : nullptr;
		const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
		const UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
		return Subsystem ? Subsystem->GetUserSettings<USharedInputBindingsUserSettings>() : nullptr;
	}

	/** The input scalar set for Key, or DefaultValue when there are no settings, no key, or no value set. */
	static float GetInputScalarOrDefault(const USharedInputBindingsUserSettings* Settings, FName Key, float DefaultValue)
	{
		return Settings && !Key.IsNone() ? Settings->GetInputScalar(Key, DefaultValue) : DefaultValue;
	}

	/** Applies Remap to the magnitude of Value, keeping its direction. A 1D value is remapped by its absolute value. */
	static FVector RemapMagnitude(EInputActionValueType ValueType, const FVector& Value, TFunctionRef<double(double)> Remap)
	{
		if (ValueType == EInputActionValueType::Axis1D)
		{
			return FVector(FMath::Sign(Value.X) * Remap(FMath::Abs(Value.X)), 0.0, 0.0);
		}

		const FVector Direction = ValueType == EInputActionValueType::Axis2D ? Value.GetSafeNormal2D() : Value.GetSafeNormal();
		const double Magnitude = ValueType == EInputActionValueType::Axis2D ? Value.Size2D() : Value.Size();
		return Direction * Remap(Magnitude);
	}
}

FInputActionValue UInputModifierSharedScalar::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const EInputActionValueType ValueType = CurrentValue.GetValueType();
	const USharedInputBindingsUserSettings* Settings = SharedInputModifiersPrivate::GetUserSettings(PlayerInput);
	if (ValueType == EInputActionValueType::Boolean || !Settings)
	{
		return CurrentValue;
	}

	const auto GetAxisScalar = [Settings](FName Key) { return Key.IsNone() ? 1.0 : static_cast<double>(Settings->GetInputScalar(Key)); };
	FVector Scalar(GetAxisScalar(XAxisKey), 1.0, 1.0);
	if (ValueType != EInputActionValueType::Axis1D)
	{
		Scalar.Y = GetAxisScalar(YAxisKey);
	}
	if (ValueType == EInputActionValueType::Axis3D)
	{
		Scalar.Z = GetAxisScalar(ZAxisKey);
	}

	Scalar = Scalar.BoundToBox(MinValueClamp, MaxValueClamp);
	return FInputActionValue(ValueType, CurrentValue.Get<FVector>() * Scalar);
}

FInputActionValue UInputModifierSharedInversion::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const EInputActionValueType ValueType = CurrentValue.GetValueType();
	const USharedInputBindingsUserSettings* Settings = SharedInputModifiersPrivate::GetUserSettings(PlayerInput);
	if (ValueType == EInputActionValueType::Boolean || !Settings)
	{
		return CurrentValue;
	}

	FVector Value = CurrentValue.Get<FVector>();
	if (!InvertXKey.IsNone() && Settings->GetInputFlag(InvertXKey))
	{
		Value.X = -Value.X;
	}
	if (!InvertYKey.IsNone() && Settings->GetInputFlag(InvertYKey))
	{
		Value.Y = -Value.Y;
	}
	return FInputActionValue(ValueType, Value);
}

FInputActionValue UInputModifierSharedDeadZone::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const EInputActionValueType ValueType = CurrentValue.GetValueType();
	if (ValueType == EInputActionValueType::Boolean)
	{
		return CurrentValue;
	}

	// Values come from player settings, so keep the outer threshold above the inner one to avoid dividing by zero.
	const USharedInputBindingsUserSettings* Settings = SharedInputModifiersPrivate::GetUserSettings(PlayerInput);
	const double InnerDeadZone = FMath::Clamp<double>(SharedInputModifiersPrivate::GetInputScalarOrDefault(Settings, InnerDeadZoneKey, DefaultInnerDeadZone), 0.0, 0.99);
	const double OuterDeadZone = FMath::Clamp<double>(SharedInputModifiersPrivate::GetInputScalarOrDefault(Settings, OuterDeadZoneKey, DefaultOuterDeadZone), InnerDeadZone + 0.01, 1.0);

	const auto ApplyDeadZone = [InnerDeadZone, OuterDeadZone](double AbsValue) { return FMath::Min(1.0, FMath::Max(0.0, AbsValue - InnerDeadZone) / (OuterDeadZone - InnerDeadZone)); };
	const auto ApplyUnscaledDeadZone = [InnerDeadZone, OuterDeadZone](double AbsValue) { return AbsValue < InnerDeadZone ? 0.0 : FMath::Min(AbsValue, OuterDeadZone); };

	FVector Value = CurrentValue.Get<FVector>();
	switch (Type)
	{
	case EDeadZoneType::Axial:
		Value.X = FMath::Sign(Value.X) * ApplyDeadZone(FMath::Abs(Value.X));
		Value.Y = FMath::Sign(Value.Y) * ApplyDeadZone(FMath::Abs(Value.Y));
		Value.Z = FMath::Sign(Value.Z) * ApplyDeadZone(FMath::Abs(Value.Z));
		break;
	case EDeadZoneType::Radial:
		Value = SharedInputModifiersPrivate::RemapMagnitude(ValueType, Value, ApplyDeadZone);
		break;
	case EDeadZoneType::UnscaledRadial:
		Value = SharedInputModifiersPrivate::RemapMagnitude(ValueType, Value, ApplyUnscaledDeadZone);
		break;
	}
	return FInputActionValue(ValueType, Value);
}

FInputActionValue UInputModifierSharedResponseCurve::ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime)
{
	const EInputActionValueType ValueType = CurrentValue.GetValueType();
	if (ValueType == EInputActionValueType::Boolean)
	{
		return CurrentValue;
	}

	const USharedInputBindingsUserSettings* Settings = SharedInputModifiersPrivate::GetUserSettings(PlayerInput);
	const double Exponent = FMath::Clamp<double>(SharedInputModifiersPrivate::GetInputScalarOrDefault(Settings, ExponentKey, DefaultExponent), 0.1, 10.0);
	if (FMath::IsNearlyEqual(Exponent, 1.0))
	{
		return CurrentValue;
	}

	const FVector Value = SharedInputModifiersPrivate::RemapMagnitude(ValueType, CurrentValue.Get<FVector>(), [Exponent](double Magnitude) { return FMath::Pow(Magnitude, Exponent); });
	return FInputActionValue(ValueType, Value);
}
