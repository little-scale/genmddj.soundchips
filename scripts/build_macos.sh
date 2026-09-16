#!/bin/bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
cmake -S "$root" -B "$root/build" -DCMAKE_BUILD_TYPE=Release '-DCMAKE_OSX_ARCHITECTURES=arm64;x86_64' -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build "$root/build" --parallel 4
ctest --test-dir "$root/build" --output-on-failure --timeout 60
for object in 'genmddj.ym2612~' 'genmddj.sn76489~' genmddj.gmi; do
 bundle="$root/build/externals/$object.mxo"
 printf 'iLaXmax2' > "$bundle/Contents/PkgInfo"
 codesign --force --sign "${SIGN_IDENTITY:--}" "$bundle"
 codesign --verify --strict --all-architectures "$bundle"
 lipo -archs "$bundle/Contents/MacOS/$object"
done
for preset in "$root"/presets/ym2612/factory/*.gmi; do
 ditto "$preset" "$root/build/externals/$(basename "$preset")"
done
python3 "$root/scripts/make_patches.py"
