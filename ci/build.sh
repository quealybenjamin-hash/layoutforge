#!/usr/bin/env bash
# Build the mod with the official Geode SDK Docker image.
# Usage: ci/build.sh <android64|win> [geode-version]
set -euo pipefail

TARGET="${1:?usage: build.sh <android64|win> [geode-version]}"
GEODE_VERSION="${2:-6.1.0}"

case "$TARGET" in
  android64) PLATFORM=android; PRESET=android64 ;;
  win)       PLATFORM=windows; PRESET=win ;;
  *) echo "unknown target: $TARGET"; exit 1 ;;
esac

IMAGE="ghcr.io/geode-sdk/geode:${PLATFORM}-${GEODE_VERSION}"
echo "target: $TARGET"
echo "image:  $IMAGE"

docker pull "$IMAGE"
docker run -d --name builder -w /src -v "$PWD:/src" "$IMAGE" sleep infinity
trap 'docker rm -f builder >/dev/null 2>&1 || true' EXIT

echo "--- configure ---"
docker exec builder cmake --preset "$PRESET" --presets-file /docker/CMakePresets.json \
  -DCMAKE_CXX_SCAN_FOR_MODULES=OFF

echo "--- build ---"
docker exec builder cmake --build --preset "$PRESET" --presets-file /docker/CMakePresets.json --parallel

echo "--- output ---"
find . -name '*.geode' -not -path './.git/*' | tee /tmp/geode-files.txt
test -s /tmp/geode-files.txt
