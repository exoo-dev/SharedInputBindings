// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "InputModifiers.h"
#include "SharedInputModifiers.generated.h"

/**
 * Multiplies each axis by an input scalar of the player's USharedInputBindingsUserSettings, e.g. a sensitivity.
 * An axis without a key, or whose key was never set, stays at 1.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Shared Scalar"))
class SHAREDINPUTBINDINGS_API UInputModifierSharedScalar : public UInputModifier
{
	GENERATED_BODY()

public:
	/** Input scalar key for the X axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName XAxisKey;

	/** Input scalar key for the Y axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName YAxisKey;

	/** Input scalar key for the Z axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName ZAxisKey;

	/** Lowest scalar applied per axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FVector MinValueClamp = FVector::ZeroVector;

	/** Highest scalar applied per axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FVector MaxValueClamp = FVector(10.0);

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};

/** Negates each axis whose input flag is set on the player's USharedInputBindingsUserSettings, e.g. an invert-Y option. */
UCLASS(NotBlueprintable, meta = (DisplayName = "Shared Inversion"))
class SHAREDINPUTBINDINGS_API UInputModifierSharedInversion : public UInputModifier
{
	GENERATED_BODY()

public:
	/** Input flag key that inverts the X axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName InvertXKey;

	/** Input flag key that inverts the Y axis. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName InvertYKey;

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};

/**
 * Dead zone whose inner and outer thresholds are input scalars of the player's USharedInputBindingsUserSettings.
 * Input between the thresholds is remapped to 0–1, like the engine's Dead Zone modifier.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Shared Dead Zone"))
class SHAREDINPUTBINDINGS_API UInputModifierSharedDeadZone : public UInputModifier
{
	GENERATED_BODY()

public:
	/** Input scalar key for the threshold below which input is ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName InnerDeadZoneKey;

	/** Input scalar key for the threshold above which input counts as full deflection. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName OuterDeadZoneKey;

	/** Inner threshold used while its key is empty or was never set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ClampMin = 0, ClampMax = 1))
	float DefaultInnerDeadZone = 0.2f;

	/** Outer threshold used while its key is empty or was never set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ClampMin = 0, ClampMax = 1))
	float DefaultOuterDeadZone = 1.0f;

	/** Whether the thresholds apply per axis or to the whole stick. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	EDeadZoneType Type = EDeadZoneType::Radial;

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};

/**
 * Raises the input's magnitude to an exponent read from the player's USharedInputBindingsUserSettings, keeping its direction.
 * 1 is linear; higher values give finer control near the center. Expects input already in the 0–1 range, e.g. after a dead zone.
 */
UCLASS(NotBlueprintable, meta = (DisplayName = "Shared Response Curve"))
class SHAREDINPUTBINDINGS_API UInputModifierSharedResponseCurve : public UInputModifier
{
	GENERATED_BODY()

public:
	/** Input scalar key for the curve exponent. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings")
	FName ExponentKey;

	/** Exponent used while its key is empty or was never set. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Settings", meta = (ClampMin = 0.1, ClampMax = 10))
	float DefaultExponent = 1.0f;

protected:
	virtual FInputActionValue ModifyRaw_Implementation(const UEnhancedPlayerInput* PlayerInput, FInputActionValue CurrentValue, float DeltaTime) override;
};
