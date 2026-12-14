#!/bin/bash
# Builds Dust Dream (AU + VST3 + Standalone) and installs it for Logic Pro.
# Usage: ./build.sh            (downloads JUCE automatically)
#        ./build.sh /path/to/JUCE   (use a JUCE folder you already have)
set -e
cd "$(dirname "$0")"

if ! command -v cmake >/dev/null 2>&1; then
    echo "CMake not found. Install it with:  brew install cmake"
    exit 1
fi

JUCE_ARG=""
if [ -n "$1" ]; then JUCE_ARG="-DJUCE_DIR=$1"; fi

cmake -B build -DCMAKE_BUILD_TYPE=Release $JUCE_ARG
cmake --build build --config Release -j"$(sysctl -n hw.ncpu)"

echo ""
echo "Refreshing the Audio Unit cache..."
killall -9 AudioComponentRegistrar 2>/dev/null || true
auval -v aumu DDrm Dust | tail -n 3

echo ""
echo "Done. Dust Dream is installed in ~/Library/Audio/Plug-Ins/Components"
echo "In Logic: add a Software Instrument track > AU Instruments > Dust > Dust Dream"
