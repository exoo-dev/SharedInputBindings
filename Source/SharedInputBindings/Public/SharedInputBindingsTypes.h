// Copyright 2026 Nicolas Pauchet. All rights reserved.

#pragma once

#include "CoreMinimal.h"
#include "NativeGameplayTags.h"
#include "SharedInputBindingsTypes.generated.h"

/** The device family a binding slot belongs to. Mouse buttons count as keyboard and mouse. */
UENUM(BlueprintType)
enum class ESharedInputBindingDevice : uint8
{
	KeyboardMouse UMETA(DisplayName = "Keyboard & Mouse"),
	Gamepad
};

/** What happens when a key is already bound to another action in the same conflict group. */
UENUM(BlueprintType)
enum class ESharedInputBindingConflictPolicy : uint8
{
	/** Both actions keep the key. */
	Allow,

	/** The new binding is rejected with a Conflict failure reason. */
	Block,

	/** The key is cleared from the other actions, then bound. */
	Replace
};

/** Which conflict group an action falls into when its key settings name none. */
UENUM(BlueprintType)
enum class ESharedInputBindingConflictScope : uint8
{
	/** Actions without an explicit group all share one group. */
	Global,

	/** Actions without an explicit group use their CategoryId; uncategorized ones share one group. */
	Category
};

/** What happens when a key is bound to a slot while another slot of the same action already holds it. */
UENUM(BlueprintType)
enum class ESharedSameActionKeyPolicy : uint8
{
	/** The binding is rejected with a DuplicateInAction failure reason. */
	Reject,

	/** The key leaves the other slot and goes to the target slot, unless the other slot cannot be remapped. */
	MoveToTargetSlot
};

/** A remapping menu category, defined once in project settings. */
USTRUCT(BlueprintType)
struct SHAREDINPUTBINDINGS_API FSharedInputBindingCategory
{
	GENERATED_BODY()

	/** Stable key referenced by each action's key settings. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input Binding Category")
	FName Id;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input Binding Category")
	FText DisplayName;

	/** Position of this category in the menu, lower first. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input Binding Category")
	int32 SortOrder = 0;
};

/** One category of the remapping menu, with its mapping names already sorted. */
USTRUCT(BlueprintType)
struct SHAREDINPUTBINDINGS_API FSharedInputBindingCategoryView
{
	GENERATED_BODY()

	/** None for actions with no category; those come last. */
	UPROPERTY(BlueprintReadOnly, Category = "Input Binding Category")
	FName CategoryId;

	UPROPERTY(BlueprintReadOnly, Category = "Input Binding Category")
	FText DisplayName;

	UPROPERTY(BlueprintReadOnly, Category = "Input Binding Category")
	TArray<FName> MappingNames;
};

/** Failure reasons added to the FailureReason container when a remapping is rejected. */
namespace SharedInputBindingsTags
{
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_UnknownProfile);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_UnknownMapping);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_InvalidSlot);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_UnknownDevice);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_WrongDevice);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_RemappingDisabled);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_KeyBlocked);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_KeyNotAllowed);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_DuplicateInAction);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_Conflict);
	SHAREDINPUTBINDINGS_API UE_DECLARE_GAMEPLAY_TAG_EXTERN(Failure_ProtectedConflict);
}
