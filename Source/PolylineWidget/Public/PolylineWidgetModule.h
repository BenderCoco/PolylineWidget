#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FPolylineWidgetModule : public IModuleInterface
{
public:
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
