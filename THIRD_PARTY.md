# Attribution and licensing

The YM2612 and SN76489 sources, headers and tables are unchanged from GENMDDJ
portable-player commit `f09b4ab978d9e5f8ba78ecb1879f49f4bb44bfdf`, under the
included MIT license. `SOURCE_SNAPSHOT.json` identifies original reference files.
The 32 factory instruments are the existing GENMDDJ bank, also covered by that license. `FACTORY_BANK.json` pins their original files. Factory display names follow the existing filename-based bank builder; sound and tracker metadata bytes are unchanged.

The fixed-point reconstruction coefficients and filter/DC-removal equations
come from the same MIT-licensed portable player. The chip-only renderer adds
causal host-sample control scheduling and rational host-rate delivery. It does
not include the tracker sequencer, ROM driver or their scheduling experiments.

The new Max adapters, controls, renderer integration, tests and documentation
are MIT licensed under the included LICENSE.

Cycling '74 max-sdk-base is pinned to commit
`c03a2922a2a8ff149165a1e2ea134e9321d6e202`. Its support files and license are in
`vendor/max-sdk-base`, reused from the existing PinkTromboneMax project.
The external resolves MaxAudioAPI from the running Max host. No SDK framework
is embedded in the distributable external. Its notice is also included in
`docs/MAX_SDK_LICENSE.txt` in the distributable package.

No Genesis Plus GX, Nuked OPN2, ROM image, or other emulator implementation is
linked into or distributed with these externals. Upstream comparison results
are described in the reference provenance ledger; those oracles are optional,
separately obtained development inputs.
