// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedPlayerMappableKeySettings.h"

#include "SharedInputBindingsDeveloperSettings.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(SharedPlayerMappableKeySettings)

#if WITH_EDITOR
void USharedPlayerMappableKeySettings::PostLoad()
{
	Super::PostLoad();

	// Picks up category renames made in project settings since the asset was saved.
	SyncDisplayCategory();
}

bool USharedPlayerMappableKeySettings::CanEditChange(const FProperty* InProperty) const
{
	if (InProperty && InProperty->GetFName() == GET_MEMBER_NAME_CHECKED(UPlayerMappableKeySettings, DisplayCategory))
	{
		return false;
	}
	return Super::CanEditChange(InProperty);
}

void USharedPlayerMappableKeySettings::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	if (PropertyChangedEvent.GetPropertyName() == GET_MEMBER_NAME_CHECKED(USharedPlayerMappableKeySettings, CategoryId))
	{
		SyncDisplayCategory();
	}
}

void USharedPlayerMappableKeySettings::SyncDisplayCategory()
{
	const USharedInputBindingsDeveloperSettings* ProjectSettings = GetDefault<USharedInputBindingsDeveloperSettings>();
	const int32 CategoryIndex = ProjectSettings->FindCategoryIndex(CategoryId);
	DisplayCategory = CategoryIndex != INDEX_NONE ? ProjectSettings->Categories[CategoryIndex].DisplayName : FText::GetEmpty();
}
#endif
