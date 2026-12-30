#include "RumahDiTangan.h"
#include "Modules/ModuleManager.h"
#include "RdtPad.h"
#include "RdtTeman.h"

DEFINE_LOG_CATEGORY(LogRdt);

class FRdtModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override { RdtPad::Register(); }
	virtual void ShutdownModule() override { RdtTeman::Stop(); RdtPad::Unregister(); }
};

IMPLEMENT_PRIMARY_GAME_MODULE(FRdtModule, RumahDiTangan, "RumahDiTangan");
