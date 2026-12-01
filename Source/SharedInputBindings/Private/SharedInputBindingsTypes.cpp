// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedInputBindingsTypes.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedInputBindingsTypes)

namespace SharedInputBindingsTags
{
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_UnknownProfile, "SharedInputBindings.Failure.UnknownProfile", "No key profile has this id.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_UnknownMapping, "SharedInputBindings.Failure.UnknownMapping", "No registered mapping in the profile has this name.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_InvalidSlot, "SharedInputBindings.Failure.InvalidSlot", "The slot is beyond the device's slot limit, or does not exist and cannot be created.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_UnknownDevice, "SharedInputBindings.Failure.UnknownDevice", "The call targets no device, or a device other than keyboard and mouse or gamepad.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_WrongDevice, "SharedInputBindings.Failure.WrongDevice", "The key belongs to another device than the slot.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_RemappingDisabled, "SharedInputBindings.Failure.RemappingDisabled", "This action cannot be remapped on this device.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_KeyBlocked, "SharedInputBindings.Failure.KeyBlocked", "The key is on the global or the action's block list.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_KeyNotAllowed, "SharedInputBindings.Failure.KeyNotAllowed", "The action has an allow list that does not contain the key.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_DuplicateInAction, "SharedInputBindings.Failure.DuplicateInAction", "The key is already bound to another slot of this action, and the project rejects same-action duplicates.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_Conflict, "SharedInputBindings.Failure.Conflict", "The key is bound to another action in the same conflict group.");
	UE_DEFINE_GAMEPLAY_TAG_COMMENT(Failure_ProtectedConflict, "SharedInputBindings.Failure.ProtectedConflict", "The key is held by a slot that cannot be remapped: another action in the same conflict group (on Replace or reset), or another slot of this action (on a move).");
}
