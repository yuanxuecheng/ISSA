#!/usr/bin/env bash
# Universal macOS build for ISA (ImmersiveSSA): VST3 + AU + Standalone.
#
#   ./scripts/build-macos.sh              # Release, arm64 + x86_64
#   CONFIG=Debug ./scripts/build-macos.sh # debug build
#   CODESIGN_ID="Developer ID Application: ..." ./scripts/build-macos.sh
#
# JUCE is not vendored, so the script clones the pinned tag on first run.
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
JUCE_TAG="${JUCE_TAG:-8.0.12}"
JUCE_DIR="$ROOT/third_party/JUCE"
BUILD_DIR="${BUILD_DIR:-$ROOT/src/build-macos}"
CONFIG="${CONFIG:-Release}"
ARCHS="${ARCHS:-arm64;x86_64}"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "This script must run on macOS (Xcode command line tools required)." >&2
  exit 1
fi

command -v cmake >/dev/null || { echo "cmake not found: brew install cmake ninja" >&2; exit 1; }
command -v xcodebuild >/dev/null || { echo "Xcode command line tools missing: xcode-select --install" >&2; exit 1; }

if [[ ! -f "$JUCE_DIR/CMakeLists.txt" ]]; then
  echo "==> cloning JUCE $JUCE_TAG"
  mkdir -p "$ROOT/third_party"
  git clone --depth 1 --branch "$JUCE_TAG" https://github.com/juce-framework/JUCE "$JUCE_DIR"
fi

echo "==> configure ($CONFIG, $ARCHS, macOS 11.0+)"
cmake -S "$ROOT/src" -B "$BUILD_DIR" \
  -G Ninja \
  -DCMAKE_BUILD_TYPE="$CONFIG" \
  -DCMAKE_OSX_ARCHITECTURES="$ARCHS" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0

echo "==> build"
cmake --build "$BUILD_DIR" --target \
  ssa_tests ImmersiveSSA_VST3 ImmersiveSSA_AU ImmersiveSSA_Standalone

echo "==> unit tests"
"$BUILD_DIR/tests/ssa_tests"

ART="$BUILD_DIR/plugin/ImmersiveSSA_artefacts/$CONFIG"
VST3="$ART/VST3/ImmersiveSSA.vst3"
AU="$ART/AU/ImmersiveSSA.component"
APP="$ART/Standalone/ImmersiveSSA.app"

for f in "$VST3" "$AU" "$APP"; do
  [[ -e "$f" ]] || { echo "missing artefact: $f" >&2; exit 1; }
done

echo "==> architectures"
lipo -archs "$VST3/Contents/MacOS/ImmersiveSSA"
lipo -archs "$AU/Contents/MacOS/ImmersiveSSA"

if [[ -n "${CODESIGN_ID:-}" ]]; then
  echo "==> codesign with hardened runtime: $CODESIGN_ID"
  for f in "$VST3" "$AU" "$APP"; do
    codesign --force --deep --timestamp --options runtime --sign "$CODESIGN_ID" "$f"
    codesign --verify --deep --strict --verbose=2 "$f"
  done
else
  echo "==> no CODESIGN_ID set: leaving the bundles ad-hoc/unsigned (fine for local use)"
fi

echo
echo "Artefacts:"
echo "  VST3  $VST3"
echo "  AU    $AU"
echo "  APP   $APP"
echo
echo "COPY_PLUGIN_AFTER_BUILD already copied them to:"
echo "  ~/Library/Audio/Plug-Ins/VST3/ImmersiveSSA.vst3"
echo "  ~/Library/Audio/Plug-Ins/Components/ImmersiveSSA.component"
echo
echo "Validate the AU with:"
echo "  auval -v aufx Ssax Imsm"
if [[ -z "${CODESIGN_ID:-}" ]]; then
  echo
  echo "If the bundles were downloaded (quarantine bit set), clear it first:"
  echo "  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/ImmersiveSSA.vst3"
  echo "  xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/ImmersiveSSA.component"
fi
