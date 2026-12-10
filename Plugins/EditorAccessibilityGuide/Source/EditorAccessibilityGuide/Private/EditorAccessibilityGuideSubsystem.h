#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "ToolsetCore/ToolsetProvider.h"
#include "EditorAccessibilityGuideSubsystem.generated.h"

class SWidget;
class SWindow;
struct FSlateEndWindowPaintArgs;

USTRUCT()
struct FEditorWidgetHighlightResult
{
    GENERATED_BODY()

    UPROPERTY()
    bool bSuccess = false;

    UPROPERTY()
    FString ErrorMessage;
};

UCLASS()
class UEditorAccessibilityGuideSubsystem : public UEditorSubsystem, public IToolsetProvider
{
    GENERATED_BODY()

public:
    bool UsesInstanceDispatch() const override { return true; }
    UObject* ResolveToolDispatchTarget() const override;
    void Deinitialize() override;

    /** Outline one visible Slate widget by its Widget Finder ref for low-vision guidance. Leaves the target available for the user to activate. Resolve ambiguity before calling. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    FEditorWidgetHighlightResult HighlightEditorWidget(const FString& WidgetRef, float DurationSeconds = 20.0f);

    /** Remove the active accessibility outline. Safe to call repeatedly. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    void ClearEditorWidgetHighlight();

private:
    void OnPostTick(float DeltaTime);
    void OnEndWindowPaint(const FSlateEndWindowPaintArgs& Args);

    TWeakPtr<SWidget> Target;
    TWeakPtr<SWindow> TargetWindow;
    double ExpiresAt = 0;
    FDelegateHandle TickHandle;
    FDelegateHandle PaintHandle;

    friend class FEditorAccessibilityGuideTest;
};
