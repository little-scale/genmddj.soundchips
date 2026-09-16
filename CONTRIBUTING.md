# Contributing

This is an early release. Report reproducible behavior through the repository's Issues page, including the object version (`info`), Max version, macOS version, processor type, sample rate and a small patch or exact message sequence. Explain the expected and actual result. Please omit personal file paths or unrelated project data.

## Development

The macOS build requires CMake 3.20+, Python 3 and Apple's command-line developer tools. The Max SDK support files are included.

```sh
bash scripts/build_macos.sh
bash scripts/package_macos.sh
```

For core/control tests without Max, including Linux:

```sh
cmake -S . -B build-core -DCMAKE_BUILD_TYPE=RelWithDebInfo -DENABLE_SANITIZERS=ON -DSANITIZERS=undefined
cmake --build build-core --parallel 4
ctest --test-dir build-core --output-on-failure --timeout 60
python3 scripts/check_release.py --source-only
```

Keep changes to the native chip snapshot explicit: `SOURCE_SNAPSHOT.json` and `FACTORY_BANK.json` verify its provenance. Avoid silently changing copied cores or factory sound bytes. Shared behavior should be tested through the engine; Max-specific changes also need a host check where practical. A standalone test is not a substitute for testing saved attributes, file dialogs or outlet behavior in Max.

Generated help and example files come from `scripts/make_patches.py`; regenerate them after editing the generator. Use a fresh `MAX_CLASS_SUFFIX` build for host testing when Max has already loaded the existing class, or restart Max. Do not commit build directories, recordings or release archives.

The current implementation is Max-only. Discuss the shared core and host boundary before introducing SuperCollider support. All contributions must be compatible with the included project and third-party licenses.
