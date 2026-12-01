// Copyright 2026 Nicolas Pauchet. All rights reserved.

#include "SharedInputBindings.h"

#include "SharedInputBindingsLog.h"

DEFINE_LOG_CATEGORY(LogSharedInputBindings);

#define LOCTEXT_NAMESPACE "FSharedInputBindingsModule"

void FSharedInputBindingsModule::StartupModule()
{
	// This code will execute after your module is loaded into memory; the exact timing is specified in the .uplugin file per-module
}

void FSharedInputBindingsModule::ShutdownModule()
{
	// This function may be called during shutdown to clean up your module.  For modules that support dynamic reloading,
	// we call this function before unloading the module.
}

#undef LOCTEXT_NAMESPACE
	
IMPLEMENT_MODULE(FSharedInputBindingsModule, SharedInputBindings)