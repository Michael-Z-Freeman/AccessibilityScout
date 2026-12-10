To add a tool that pulls up and highlights menu items in Unreal Editor using Unreal's official Unreal MCP plugin (ModelContextProtocol), you extend the Toolset Registry and combine it with Slate UI hooks to open menus and draw a visual highlight over the target widget.

1. How Unreal MCP Extensions Work

Unreal MCP (ModelContextProtocol) exposes editor capabilities by discovering tools from toolsets registered with Unreal's Toolset Registry.

⚬ Choose C++ vs. Python:
  ⚬ C++ is the cleaner fit when walking the live Slate widget tree, inspecting FWidgetPath geometry, or spawning custom Slate/tutorial highlight overlays.
  ⚬ Python is fast for prototyping and scripting editor actions (Content/Python + init_unreal.py registering a unreal.ToolsetDefinition subclass with @toolset_registry.tool_call(...)), though deep Slate widget inspection and custom paint overlays are more direct in C++.
⚬ Game-thread execution: Unreal MCP runs tool calls one at a time on the game thread, which is safe for mutating Slate UI state—provided you do not block the game thread waiting for user clicks inside a synchronous tool call.
⚬ Hot-reloading tools: After updating a Python toolset and reloading its module, run ModelContextProtocol.RefreshTools in the editor console so the registry picks up changes (clients may need to reconnect).

2. Pulling Up a Menu in the Editor

Because Unreal Editor's menus, toolbars, and context popups are Slate widgets, "pulling up" a menu generally takes one of two approaches:

1. Triggering an existing menu or command:
  ⚬ Invoke an editor command, toolbar/menu entry, or FSlateApplication::Get().PushMenu(...) (passing a FMenuBuilder::MakeWidget() result, screen position, and popup transition).
  ⚬ Note that some top-level or context menus are constructed dynamically when opened or bound to specific context objects (such as selected actors or assets), so your tool should accept structured identifiers (e.g., menu name, section/item label, or asset/actor path) rather than assuming a static widget pointer.
2. Opening a guided or synthetic menu popup:
  ⚬ If a specific submenu is buried or dynamically built on click, your tool can open the parent menu first, wait a tick or two so Slate lays out the popup window, and then locate the child item.

3. Highlighting the Target Menu Item

Highlighting a menu item in Unreal Editor comes down to finding the widget's screen rect and rendering an attention indicator over it without breaking focus or dismissal rules:

⚬ Locate the widget in Slate:
  ⚬ Traverse active Slate windows/widgets via FSlateApplication to match visible menu item widgets by label text, tooltip, or widget metadata/tag.
  ⚬ Read its FGeometry (GetAbsolutePosition() / GetLocalSize() or GetPaintSpaceGeometry()) once layout has ticked so the highlight aligns with the actual rendered item.
⚬ Render a non-intrusive highlight:
  ⚬ Overlay / bounding box / pulse: Draw a glowing border, arrow, or callout badge at the item's screen coordinates (using a lightweight overlay widget or custom paint pass) so the user sees which item to click.
  ⚬ Avoid stealing focus or dismissing the popup: Calling SetAllUserFocus or clicking outside the popup can close transient Slate menus—prefer visual callouts/borders and optional keyboard/focus hints only when appropriate for that menu type.
  ⚬ Auto-clear: Add a timeout, a ClearMenuHighlight tool, or dismissal on user input/menu close so stale highlights do not linger across steps.

4. Recommended Tool Design & Workflow

Instead of a single brittle "click and highlight" tool, expose small, composable tools in your toolset:

1. open_editor_menu(menu_id, context_target?) — Opens the target menu or context menu and returns available visible item labels.
2. highlight_menu_item(item_label, duration_seconds?) — Finds the matching visible menu item widget, computes its screen bounds, and displays the highlight overlay.
3. clear_menu_highlight() — Removes any active highlight overlay.

For testing, use the MCP Inspector (npx @modelcontextprotocol/inspector connected to [http://127.0.0.1:8000/mcp](http://127.0.0.1:8000/mcp)) to verify tool schemas, parameters, and return values directly before wiring them into an AI agent prompt.