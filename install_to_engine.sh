#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENGINE_DIR="${UE_ENGINE_DIR:-/Volumes/RecordBoxNVMe/Epic Games/UE_5.9/Engine}"
PROJECT_FILE="$SCRIPT_DIR/AccessibilityScout.uproject"
SRC_PLUGIN="$SCRIPT_DIR/Plugins/EditorAccessibilityGuide"
DST_PLUGIN="$ENGINE_DIR/Plugins/Marketplace/EditorAccessibilityGuide"

if pgrep -f "$PROJECT_FILE" >/dev/null 2>&1; then
    echo "Error: UnrealEditor is currently running AccessibilityScout.uproject."
    echo "Close UnrealEditor first so UnrealBuildTool writes a clean (non-hot-reload) dylib."
    exit 1
fi

# Clean any stale hot-reload dylibs before building
rm -f "$SRC_PLUGIN/Binaries/Mac/"libUnrealEditor-EditorAccessibilityGuide-[0-9]*.dylib

echo "Building AccessibilityScoutEditor..."
"$ENGINE_DIR/Build/BatchFiles/Mac/Build.sh" AccessibilityScoutEditor Mac Development "$PROJECT_FILE"

DYLIB_SRC="$SRC_PLUGIN/Binaries/Mac/libUnrealEditor-EditorAccessibilityGuide.dylib"
if [[ ! -f "$DYLIB_SRC" ]]; then
    echo "Error: Expected built dylib not found at $DYLIB_SRC"
    exit 1
fi

echo "Installing standalone plugin to $DST_PLUGIN..."
rm -rf "$DST_PLUGIN"
mkdir -p "$DST_PLUGIN/Binaries/Mac"
cp "$SRC_PLUGIN/EditorAccessibilityGuide.uplugin" "$DST_PLUGIN/"
cp "$SRC_PLUGIN/Binaries/Mac/UnrealEditor.modules" "$DST_PLUGIN/Binaries/Mac/"
cp "$SRC_PLUGIN/Binaries/Mac/UnrealEditor.uclasses" "$DST_PLUGIN/Binaries/Mac/"
cp "$DYLIB_SRC" "$DST_PLUGIN/Binaries/Mac/"

DYLIB_DST="$DST_PLUGIN/Binaries/Mac/libUnrealEditor-EditorAccessibilityGuide.dylib"

# Add relative @loader_path rpaths for Engine/Plugins/Marketplace/EditorAccessibilityGuide/Binaries/Mac
for rpath in \
    "@loader_path/../../../../../Binaries/Mac" \
    "@loader_path/../../../../Experimental/WidgetHelper/Binaries/Mac" \
    "@loader_path/../../../../Experimental/ToolsetRegistry/Binaries/Mac" \
    "@loader_path/../../../../Experimental/Toolsets/SlateInspectorToolset/Binaries/Mac"; do
    install_name_tool -add_rpath "$rpath" "$DYLIB_DST" 2>/dev/null || true
done

# Re-apply ad-hoc signature required on Apple Silicon after modifying load commands
codesign --force --sign - "$DYLIB_DST"

echo "Done! Installed standalone EditorAccessibilityGuide to:"
echo "  $DST_PLUGIN"
