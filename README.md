# Unreal Editor Accessibility Guide

An editor-only accessibility tool for Unreal 5.9 and 5.10. It draws a pulsing pink outline with a dark border around a Slate control, menu item, setting or Outliner row. The user decides whether to activate the control.

## Screenshots

**Prompt:** *Highlight the Camera Options button in unreal editor.*

![Highlighted Camera Options button in Unreal Engine 5.10.0](docs/images/camera-options-highlight.jpg)

**Prompt:** *Now highlight "LandscapeStreamingProxy_1_2_0"*

![Highlighted Outliner entry in Unreal Engine 5.10.0](docs/images/outliner-highlight.jpg)

**Prompt:** *Now highlight "Default Tile Grid Color" in preferences.*

![Highlighted Preferences entry in Unreal Engine 5.10.0](docs/images/preferences-highlight.jpg)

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

## Find a control in one call

Call `FindAndHighlight` on `EditorAccessibilityGuide.EditorAccessibilityGuideSubsystem` first. Pass the control label, tooltip, tag, property name, or Outliner label as `query`. For a menu path, separate each step with a space, `>`, and another space. The tool opens intermediate menus and leaves the last command untouched.

| Example query | Recommended scope |
| --- | --- |
| Camera Options | Viewport |
| Show > Collision | Viewport |
| Show > Foliage > Show All | Viewport |
| Default Tile Grid Color | EditorPreferences |
| Project Name | ProjectSettings |
| SkyLight | Outliner |

`scope` defaults to `Auto`. Auto tries the visible interface first, then looks up an exact Outliner label or settings property for a single name. Use `Visible` to limit discovery to the current interface. Use a specific scope for hidden tabs or duplicate labels. The Outliner search uses the existing tree, respects its filters and preserves the actor selection. Settings lookup supports reflected properties. Custom controls may need the individual tools below.

The result is a Widget Finder ref for the highlighted control. A missing or ambiguous target returns an error. The outline stays until the user clicks, types a non-modifier key without Command, or calls `ClearEditorWidgetHighlight`. Set `durationSeconds` to a positive number for a timed outline. A new search or explicit clear cancels pending navigation.

## Individual tools

Use `SearchEditorMenuItems` to discover menu and command names. Its snapshot is refreshed after 15 seconds or a text revision change. For a custom route, start Widget Finder once per session, use `Query` or a bounded `WaitForQuery` to obtain current refs, then call `OpenEditorMenu` or `HighlightEditorWidget`. Use `OpenSettingsSection` for a known settings destination and `ScrollPaneToItem` for a specific scrollable pane. An incomplete scan is distinct from a confirmed miss. The original `RevealActorInOutliner` selects the actor and frames it.

## Reproduce and verify

Run the `Editor.AccessibilityGuide` tests in Session Frontend's Automation tab or enter `Automation RunTests Editor.AccessibilityGuide` in the editor console. Use a disposable project in a rendered desktop editor. These tests open windows, temporarily change the UI scale and click a fixture button. Keep the test window in the foreground. The tests cover ambiguous labels, nested popups, invalid settings, tall rows and cancellation, and verify that highlighting never activates the command.

For a live review, try the example requests at default and increased editor UI scale. Move the editor window, dismiss the popup, and check that the outline follows the widget and clears. Check that Collision's checked state stays the same. Try pressing Escape and clicking a highlighted entry yourself to verify normal input.
