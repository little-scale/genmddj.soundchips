# Release preparation

The initial release is a prerelease while the interface is still evolving. Release publication is a deliberate maintainer action; CI builds downloadable artifacts but does not publish a GitHub release.

## Prepare

1. Update the version in `CMakeLists.txt`, `package-info.json`, the `info` string in `src/Commands.cpp`, and the README/controls headings. Bundle metadata uses the CMake version. The release checker rejects inconsistent versions.
2. Update `CHANGELOG.md` and `docs/releases/vVERSION.md`. Keep tested platforms distinct from merely compiled platforms, and SuperCollider plans distinct from shipped functionality.
3. Run `bash scripts/build_macos.sh`, then the sanitizer instructions in `CONTRIBUTING.md`. Repeat live Max checks when changed behavior affects host integration. Keep the resulting validation reports in `docs/`; recordings and test builds stay local.
4. Run `bash scripts/package_macos.sh`. It uses a fresh staging folder, validates the ZIP and writes `dist/genmddj.soundchips-max-VERSION-macOS-universal.zip.sha256`.
5. Confirm the GitHub build workflow passes from the intended source commit. Source-only checks cover hashes, versions, patch connections and bounds; macOS checks also verify all three universal signed bundles and their package contents.

## Draft and publish

Prepare a GitHub **draft prerelease** with the version tag, exact source commit, release notes, ZIP and checksum. Review the draft before publishing. The draft must point at the tested commit, not a moving development branch. Publishing creates the release tag if it does not yet exist.

Do not attach build directories, private recordings, local credentials or debug-suffix externals. GitHub's automatic source archives are separate from the installable Max package.

After downloading both release assets, verify the checksum from their directory:

```sh
shasum -a 256 -c genmddj.soundchips-max-0.1.8-macOS-universal.zip.sha256
```

Continue subsequent work in new commits and record changes under Unreleased. The single source repository is intended to produce separate Max and SuperCollider packages once the latter exists.
