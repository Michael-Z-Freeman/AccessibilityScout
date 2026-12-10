#include "EditorAccessibilityGuideSubsystem.h"

#include "Editor.h"
#include "Framework/Application/SlateApplication.h"
#include "HAL/PlatformTime.h"
#include "Layout/Clipping.h"
#include "Layout/WidgetPath.h"
#include "Rendering/DrawElements.h"
#include "SlateCoreDelegates.h"
#include "WHRefCache.h"
#include "Widgets/SWindow.h"

namespace
{
    TSharedPtr<SWindow> FindVisibleWindow(const TSharedRef<SWidget>& Widget)
    {
        FWidgetPath Path;
        if (FSlateApplication::Get().GeneratePathToWidgetUnchecked(Widget, Path) && Path.IsValid())
        {
            const TSharedRef<SWindow> Window = Path.GetWindow();
            if (Window->IsVisible() && !Window->IsWindowMinimized())
            {
                return Window;
            }
        }
        return nullptr;
    }

    bool HasVisiblePaintBounds(const SWidget& Widget, const FGeometry& WindowGeometry)
    {
        FSlateRect Bounds = Widget.GetPaintSpaceGeometry().GetRenderBoundingRect()
            .IntersectionWith(WindowGeometry.GetRenderBoundingRect());
        const TOptional<FSlateClippingState>& Clip = Widget.GetCurrentClippingState();
        if (Clip && Clip->ScissorRect)
        {
            Bounds = Bounds.IntersectionWith(Clip->ScissorRect->GetBoundingBox());
        }
        return Bounds.Right > Bounds.Left && Bounds.Bottom > Bounds.Top;
    }

    void RequestRepaint(const TWeakPtr<SWindow>& WeakWindow, const TWeakPtr<SWidget>& WeakWidget = nullptr)
    {
        if (const TSharedPtr<SWidget> Widget = WeakWidget.Pin())
        {
            Widget->Invalidate(EInvalidateWidgetReason::Paint);
        }
        if (const TSharedPtr<SWindow> Window = WeakWindow.Pin())
        {
            Window->Invalidate(EInvalidateWidgetReason::Paint);
        }
    }
}

UObject* UEditorAccessibilityGuideSubsystem::ResolveToolDispatchTarget() const
{
    return GEditor ? GEditor->GetEditorSubsystem<UEditorAccessibilityGuideSubsystem>() : nullptr;
}

FEditorWidgetHighlightResult UEditorAccessibilityGuideSubsystem::HighlightEditorWidget(
    const FString& WidgetRef, float DurationSeconds)
{
    if (!FSlateApplication::IsInitialized())
    {
        return {false, TEXT("The editor Slate UI is unavailable.")};
    }
    if (!FMath::IsFinite(DurationSeconds) || DurationSeconds <= 0.0f)
    {
        return {false, TEXT("DurationSeconds must be a finite, positive number.")};
    }

    const TSharedPtr<SWidget> Widget = UE::WidgetHelper::FWidgetRefCache::Get().ResolveRef(FStringView(WidgetRef));
    if (!Widget)
    {
        return {false, TEXT("Unknown or stale widget ref. Query Widget Finder for a current ref.")};
    }
    const TSharedPtr<SWindow> Window = FindVisibleWindow(Widget.ToSharedRef());
    if (!Window)
    {
        return {false, TEXT("The widget is hidden or detached. Open its menu, tab, or window and query again.")};
    }
    const FVector2D Size = Widget->GetPaintSpaceGeometry().GetLocalSize();
    if (Size.X <= 0 || Size.Y <= 0)
    {
        return {false, TEXT("The widget has no arranged bounds. Wait for Slate to lay it out and try again.")};
    }
    if (!HasVisiblePaintBounds(*Widget, Window->GetWindowGeometryInWindow()))
    {
        return {false, TEXT("The widget is outside the visible area. Scroll it into view and query again.")};
    }

    const TWeakPtr<SWindow> PreviousWindow = TargetWindow;
    const TWeakPtr<SWidget> PreviousTarget = Target;

    Target = Widget;
    TargetWindow = Window;
    ExpiresAt = FPlatformTime::Seconds() + DurationSeconds;
    if (!TickHandle.IsValid())
    {
        TickHandle = FSlateApplication::Get().OnPostTick().AddUObject(this, &ThisClass::OnPostTick);
        // Widget Finder uses this engine-internal hook to paint over native Slate popups.
        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        PaintHandle = FSlateCoreDelegates::OnEndWindowPaint().AddUObject(this, &ThisClass::OnEndWindowPaint);
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
    }
    if (PreviousWindow.IsValid() && PreviousWindow != TargetWindow)
    {
        RequestRepaint(PreviousWindow, PreviousTarget);
    }
    RequestRepaint(TargetWindow, Target);
    return {true, {}};
}

void UEditorAccessibilityGuideSubsystem::ClearEditorWidgetHighlight()
{
    const TWeakPtr<SWindow> PreviousWindow = TargetWindow;
    const TWeakPtr<SWidget> PreviousTarget = Target;

    if (TickHandle.IsValid() && FSlateApplication::IsInitialized())
    {
        FSlateApplication::Get().OnPostTick().Remove(TickHandle);
    }
    if (PaintHandle.IsValid())
    {
        PRAGMA_DISABLE_DEPRECATION_WARNINGS
        FSlateCoreDelegates::OnEndWindowPaint().Remove(PaintHandle);
        PRAGMA_ENABLE_DEPRECATION_WARNINGS
    }
    TickHandle.Reset();
    PaintHandle.Reset();
    Target.Reset();
    TargetWindow.Reset();
    RequestRepaint(PreviousWindow, PreviousTarget);
}

void UEditorAccessibilityGuideSubsystem::Deinitialize()
{
    ClearEditorWidgetHighlight();
    Super::Deinitialize();
}

void UEditorAccessibilityGuideSubsystem::OnPostTick(float DeltaTime)
{
    const TSharedPtr<SWidget> Widget = Target.Pin();
    if (!Widget || FPlatformTime::Seconds() >= ExpiresAt)
    {
        ClearEditorWidgetHighlight();
        return;
    }
    const TSharedPtr<SWindow> Window = FindVisibleWindow(Widget.ToSharedRef());
    if (!Window || Window != TargetWindow.Pin())
    {
        ClearEditorWidgetHighlight();
    }
}

void UEditorAccessibilityGuideSubsystem::OnEndWindowPaint(const FSlateEndWindowPaintArgs& Args)
{
    if (!IsInGameThread() || FPlatformTime::Seconds() >= ExpiresAt || TargetWindow.Pin().Get() != &Args.Window)
    {
        return;
    }
    const TSharedPtr<SWidget> Widget = Target.Pin();
    if (!Widget || !HasVisiblePaintBounds(*Widget, Args.WindowGeometry))
    {
        return;
    }
    const FGeometry& Geometry = Widget->GetPaintSpaceGeometry();
    const FVector2f Size(Geometry.GetLocalSize());
    if (Size.X <= 0 || Size.Y <= 0)
    {
        return;
    }

    const TArray<FVector2f> Points = {{0, 0}, {Size.X, 0}, Size, {0, Size.Y}, {0, 0}};
    const FPaintGeometry PaintGeometry = Geometry.ToPaintGeometry();
    const float Scale = Geometry.GetAccumulatedLayoutTransform().GetScale();
    const TOptional<FSlateClippingState>& Clip = Widget->GetCurrentClippingState();
    if (Clip)
    {
        Args.OutDrawElements.GetClippingManager().PushClippingState(*Clip);
    }
    FSlateDrawElement::MakeLines(Args.OutDrawElements, ++Args.InOutLayerId, PaintGeometry,
        Points, ESlateDrawEffect::None, FLinearColor::Black, true, 8.0f * Scale);
    FSlateDrawElement::MakeLines(Args.OutDrawElements, ++Args.InOutLayerId, PaintGeometry,
        Points, ESlateDrawEffect::None, FLinearColor::White, true, 4.0f * Scale);
    if (Clip)
    {
        Args.OutDrawElements.PopClip();
    }
}
