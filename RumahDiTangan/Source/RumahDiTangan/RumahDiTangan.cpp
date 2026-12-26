#include "RumahDiTangan.h"
#include "Modules/ModuleManager.h"
#include "RdtPad.h"

DEFINE_LOG_CATEGORY(LogRdt);

class FRdtModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override { RdtPad::Register(); }
	virtual void ShutdownModule() override { RdtPad::Unregister(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FRdtModule, RumahDiTangan, "RumahDiTangan");
