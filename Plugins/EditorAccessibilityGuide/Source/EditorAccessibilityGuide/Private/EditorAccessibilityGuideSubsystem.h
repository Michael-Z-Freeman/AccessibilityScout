#pragma once

#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "ToolsetCore/ToolsetProvider.h"
#include "EditorAccessibilityGuideSubsystem.generated.h"

class FAccessibilityGuideInputProcessor;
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

USTRUCT()
struct FEditorMenuOpenResult
{
    GENERATED_BODY()

    UPROPERTY()
    bool bSuccess = false;

    UPROPERTY()
    FString ErrorMessage;
};

USTRUCT()
struct FEditorRevealResult
{
    GENERATED_BODY()

    UPROPERTY()
    bool bSuccess = false;

    UPROPERTY()
    FString ErrorMessage;

    UPROPERTY()
    FString MatchedLabel;
};

USTRUCT()
struct FEditorScrollToItemResult
{
    GENERATED_BODY()

    UPROPERTY()
    bool bSuccess = false;

    UPROPERTY()
    FString ErrorMessage;

    UPROPERTY()
    FString MatchedWidgetRef;

    UPROPERTY()
    FString MatchedText;
};

USTRUCT()
struct FEditorMenuItemMatch
{
    GENERATED_BODY()

    UPROPERTY()
    FString Source;

    UPROPERTY()
    FString MenuName;

    UPROPERTY()
    FString SectionName;

    UPROPERTY()
    FString EntryName;

    UPROPERTY()
    FString Label;

    UPROPERTY()
    FString ToolTip;

    UPROPERTY()
    FString Shortcut;

    UPROPERTY()
    bool bIsSubMenu = false;
};

USTRUCT()
struct FEditorMenuSearchResult
{
    GENERATED_BODY()

    UPROPERTY()
    bool bSuccess = false;

    UPROPERTY()
    FString ErrorMessage;

    UPROPERTY()
    int32 TotalMatches = 0;

    UPROPERTY()
    TArray<FEditorMenuItemMatch> Matches;
};

UCLASS()
class UEditorAccessibilityGuideSubsystem : public UEditorSubsystem, public IToolsetProvider
{
    GENERATED_BODY()

public:
    bool UsesInstanceDispatch() const override { return true; }
    UObject* ResolveToolDispatchTarget() const override;
    void Deinitialize() override;

    /** Search registered Unreal Editor menus and UI commands by label, tooltip, name, or menu path to discover where an item lives before opening menus. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "ReadOnly"), Category = "Editor Accessibility")
    FEditorMenuSearchResult SearchEditorMenuItems(const FString& Query, int32 MaxResults = 30);

    /** Programmatically open or close a menu, combo button, or submenu by its Widget Finder ref without moving the mouse cursor. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    FEditorMenuOpenResult OpenEditorMenu(const FString& WidgetRef, bool bOpen = true);

    /** Open Editor Preferences or Project Settings directly to a section (e.g. Container="Editor", Category="General", Section="Performance") without filtering out surrounding settings. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    FEditorMenuOpenResult OpenSettingsSection(const FString& ContainerName, const FString& CategoryName, const FString& SectionName);

    /** Expand parent folders and scroll the Scene Outliner directly to an actor or folder by label without typing into the search box. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    FEditorRevealResult RevealActorInOutliner(const FString& ItemLabel);

    /** Programmatically scroll any SScrollBox or virtualized STableViewBase (Details, ListView, TreeView, TileView, Outliner, etc.) to an item matching ItemText without filtering or moving the mouse cursor, returning a highlightable WidgetRef. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    FEditorScrollToItemResult ScrollPaneToItem(const FString& PaneWidgetRef, const FString& ItemText);

    /** Outline one visible Slate widget by its Widget Finder ref for low-vision guidance. Stays active until the user interacts with the editor UI (or until DurationSeconds elapses if > 0). */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    FEditorWidgetHighlightResult HighlightEditorWidget(const FString& WidgetRef, float DurationSeconds = 0.0f);

    /** Remove the active accessibility outline. Safe to call repeatedly. */
    UFUNCTION(meta = (AICallable, AIAccessMode = "Write"), Category = "Editor Accessibility")
    void ClearEditorWidgetHighlight();

private:
    void OnPostTick(float DeltaTime);
    void OnEndWindowPaint(const FSlateEndWindowPaintArgs& Args);

    TWeakPtr<SWidget> Target;
    TWeakPtr<SWindow> TargetWindow;
    double StartedAt = 0;
    double ExpiresAt = 0;
    bool bPendingClearFromInput = false;
    FDelegateHandle TickHandle;
    FDelegateHandle PaintHandle;
    TSharedPtr<FAccessibilityGuideInputProcessor> InputProcessor;

    friend class FAccessibilityGuideInputProcessor;
    friend class FEditorAccessibilityGuideTest;
};
