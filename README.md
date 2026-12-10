# Unreal Editor Accessibility Guide

An editor-only Unreal 5.9 accessibility tool. It gives an MCP client a steady black-and-white outline around a Slate menu entry or toolbar control while the user retains control of the command.

## Use with Unreal MCP

On this Mac, `EditorAccessibilityGuide` is installed as a standalone Engine Marketplace plugin at:
`/Volumes/RecordBoxNVMe/Epic Games/UE_5.9/Engine/Plugins/Marketplace/EditorAccessibilityGuide`

Epic's official `ModelContextProtocol` plugin remains completely unmodified. Open any regular UE 5.9 project and use its existing Unreal MCP connection (`http://127.0.0.1:8000/mcp`). If the server is disabled in editor preferences, launch the editor with `-ModelContextProtocolStartServer`. The toolset is `EditorAccessibilityGuide.EditorAccessibilityGuideSubsystem`.

Because `EditorAccessibilityGuide` is a standalone plugin with `EnabledByDefault: true`, you can disable it per-project in **Edit → Plugins** without affecting Unreal MCP.

After an Unreal Engine 5.9 patch/update (which changes the engine `BuildId`), close Unreal Editor and re-run `./install_to_engine.sh` from this directory to rebuild and reinstall the standalone plugin.

## Rebuild and install from source

Close Unreal Editor, then run from this directory with the selected Xcode toolchain:

```bash
./install_to_engine.sh
```

This builds `Plugins/EditorAccessibilityGuide/EditorAccessibilityGuide.uplugin` directly via Unreal Automation Tool (`BuildPlugin`) and installs it to the Engine's `Plugins/Marketplace/EditorAccessibilityGuide` folder without requiring a wrapper `.uproject`.

## Agent workflow

1. Call `SearchEditorMenuItems` (on `EditorAccessibilityGuide.EditorAccessibilityGuideSubsystem`) to search UE's registered menus and UI commands by label, tooltip, shortcut, or menu name.
2. Start Widget Finder's service if needed (`WidgetFinder.WidgetFinderSubsystem.StartService`), then use `Query` / `WaitForQuery` to get the `WidgetRef` of the menu, combo button, or submenu opener.
3. Call `OpenEditorMenu(widgetRef)` to programmatically open the menu or submenu **without moving the OS mouse cursor**. Wait for the child item with a bounded `WaitForQuery`.
4. Pass the final control's ref to `HighlightEditorWidget` (default duration: 20 seconds). Leave the final control available for the user, and call `ClearEditorWidgetHighlight` if requested.

Example requests include “Open the viewport Show menu and highlight Collision,” “Point out the viewport's Show button,” and “Open Show → Foliage and highlight Show All.”

The MCP arguments are `widgetRef` and optional `durationSeconds`. For the viewport Show dropdown on 5.9, scope the opener search to `under(type(SLevelViewport))` and use the Show tooltip. In the popup, match the Collision row with `and(type(SMenuEntryBlock),tag(Collision),visible(true),detached(false))`. After hovering the Foliage opener, wait for the submenu row with `and(type(SMenuEntryBlock),has(displaytext(Show All)),visible(true),detached(false))`. Query for fresh refs each session.

## Reproduce and verify

Run `Editor.AccessibilityGuide.LiveSlate` in Session Frontend's Automation tab or enter `Automation RunTests Editor.AccessibilityGuide.LiveSlate` in the editor console. The test needs a rendered desktop editor with the disposable project and foreground test window. It exercises a nested popup and checks that the final click, performed by the test, is the only activation.

For a live review, try the example requests at default and increased editor UI scale. Move the editor window, dismiss the popup, and check that the outline follows the widget and clears. Check that Collision's checked state stays the same. Try pressing Escape and clicking a highlighted entry yourself to verify normal input.

For upstream review, port the outline into Widget Finder's editor module and reuse its paint implementation. Include the fixture coverage and the live reproduction steps with the source patch. The prototype uses the same engine-internal end-of-window paint delegate as Epic's Widget Finder.
