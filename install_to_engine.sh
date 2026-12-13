#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ENGINE_DIR="${UE_ENGINE_DIR:-/Volumes/RecordBoxNVMe/Epic Games/UE_5.9/Engine}"
PLUGIN_UPLUGIN="$SCRIPT_DIR/Plugins/EditorAccessibilityGuide/EditorAccessibilityGuide.uplugin"
DST_PLUGIN="$ENGINE_DIR/Plugins/Marketplace/EditorAccessibilityGuide"

if pgrep -x UnrealEditor >/dev/null 2>&1; then
    echo "Error: UnrealEditor is currently running."
    echo "Close UnrealEditor first so the installed Marketplace plugin can be updated cleanly."
    exit 1
fi

# Use a canonical non-symlinked path (macOS /var -> /private/var causes UBA errors)
STAGING_DIR="$(mktemp -d "$SCRIPT_DIR/.build_staging.XXXXXX")"
trap 'rm -rf "$STAGING_DIR"' EXIT

echo "Building standalone plugin EditorAccessibilityGuide..."
"$ENGINE_DIR/Build/BatchFiles/RunUAT.sh" BuildPlugin \
    -Plugin="$PLUGIN_UPLUGIN" \
    -Package="$STAGING_DIR/EditorAccessibilityGuide" \
    -TargetPlatforms=Mac \
    -Rocket

PKG_DIR="$STAGING_DIR/EditorAccessibilityGuide"
DYLIB_SRC="$PKG_DIR/Binaries/Mac/libUnrealEditor-EditorAccessibilityGuide.dylib"
if [[ ! -f "$DYLIB_SRC" ]]; then
    echo "Error: Expected built dylib not found at $DYLIB_SRC"
    exit 1
fi

echo "Installing standalone plugin to $DST_PLUGIN..."
rm -rf "$DST_PLUGIN"
mkdir -p "$DST_PLUGIN/Binaries/Mac"
# Merge EnabledByDefault: true into BuildPlugin's packaged .uplugin (which sets Installed: true)
python3 -c '
import json, sys
with open(sys.argv[1]) as f:
    data = json.load(f)
data["EnabledByDefault"] = True
with open(sys.argv[2], "w") as f:
    json.dump(data, f, indent="\t")
    f.write("\n")
' "$PKG_DIR/EditorAccessibilityGuide.uplugin" "$DST_PLUGIN/EditorAccessibilityGuide.uplugin"
cp -R "$PKG_DIR/Source" "$DST_PLUGIN/"
if [[ -d "$PKG_DIR/Intermediate" ]]; then
    cp -R "$PKG_DIR/Intermediate" "$DST_PLUGIN/"
fi
cp "$PKG_DIR/Binaries/Mac/UnrealEditor.modules" "$DST_PLUGIN/Binaries/Mac/"
cp "$PKG_DIR/Binaries/Mac/UnrealEditor.uclasses" "$DST_PLUGIN/Binaries/Mac/"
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
