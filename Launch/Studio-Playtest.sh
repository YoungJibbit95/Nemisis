#!/bin/sh
# Use the project as the working directory for StudioClips and saved maps.
set -eu
cd "$(dirname "$0")/.."
game=${NEMISIS_GAME:-build/playtest-vulkan/nemisis_game}
if [ ! -x "$game" ]; then
    echo "Build nemisis_game first, or set NEMISIS_GAME to its executable." >&2
    exit 1
fi
exec "$game" --map "${1:-configs/maps/aurelia-reference.world.json}"
