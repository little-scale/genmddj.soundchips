#!/bin/bash
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
version="$(python3 -c 'import json,sys; print(json.load(open(sys.argv[1]))["version"])' "$root/package-info.json")"
python3 "$root/scripts/check_release.py" --source-only
mkdir -p "$root/dist"
stage="$(mktemp -d "$root/dist/.release-stage.XXXXXX")"
trap 'rm -rf "$stage"' EXIT
package="$stage/genmddj.soundchips"
mkdir -p "$package/externals"
for name in README.md LICENSE THIRD_PARTY.md CHANGELOG.md CONTRIBUTING.md FACTORY_BANK.json package-info.json help examples docs presets; do
 ditto "$root/$name" "$package/$name"
done
for object in 'genmddj.ym2612~' 'genmddj.sn76489~' genmddj.gmi; do
 ditto "$root/build/externals/$object.mxo" "$package/externals/$object.mxo"
 codesign --verify --strict --all-architectures "$package/externals/$object.mxo"
done
for preset in "$root"/presets/ym2612/factory/*.gmi; do
 ditto "$preset" "$package/externals/$(basename "$preset")"
done
archive="genmddj.soundchips-max-$version-macOS-universal.zip"
ditto -c -k --norsrc --keepParent "$package" "$stage/$archive"
python3 "$root/scripts/check_release.py" --archive "$stage/$archive"
mv "$stage/$archive" "$root/dist/$archive"
(cd "$root/dist" && shasum -a 256 "$archive" > "$archive.sha256")
echo "$root/dist/$archive"
