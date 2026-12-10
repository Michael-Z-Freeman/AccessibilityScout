#include "EditorAccessibilityGuideSubsystem.h"
#include "Modules/ModuleManager.h"
#include "ToolsetRegistry/UToolsetRegistry.h"

class FEditorAccessibilityGuideModule : public IModuleInterface
{
    void StartupModule() override
    {
        UToolsetRegistry::RegisterToolsetClass(UEditorAccessibilityGuideSubsystem::StaticClass());
    }

    void ShutdownModule() override
    {
        if (UToolsetRegistry::IsAvailable())
        {
            UToolsetRegistry::UnregisterToolsetClass(UEditorAccessibilityGuideSubsystem::StaticClass());
        }
    }
};

IMPLEMENT_MODULE(FEditorAccessibilityGuideModule, EditorAccessibilityGuide)
