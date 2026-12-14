# Changelog

## Unreleased

Ongoing development after the initial Max prerelease. SuperCollider support is planned and is not yet implemented.

- `genmddj.ym2612~` now imports and exports GENMDDJ FM `.gmi` patches with per-operator SSG-EG. `genmddj.gmi` reports the actual envelope flags alongside AM in logical operator order. Existing Max banks and older AM-only patches remain compatible.

## 0.1.8 — Initial prerelease

The first public release keeps the development version number 0.1.8. Earlier 0.1.x iterations were local development checkpoints.

- YM2612 emulation: ladder-character stereo mix and six clean channel stereo pairs, DAC input, musical frequency controls and native operator ranges.
- Genesis SN76489 emulation: mono mix and four channel stems, with optional per-channel attack–hold–release envelopes.
- PAL defaults, NTSC switching, scalar/signal inputs and native Max attributes for global settings.
- Channel-addressed controls, all-channel broadcasts and YM MIDI-note messages with carrier TL velocity adjustment.
- Zero-based, naturally ordered GMI folder banks; embedded Max instrument state; preset recall preserves channel panning.
- Separate `genmddj.gmi` data object with startup bank loading, indexed recall, metadata and logical operator lists for editor controls.
- 32 editable factory instruments, three help patches and seven examples.
- macOS universal bundles, six standalone test suites, sanitizer checks and documented Max 9.1.4 host verification.

### Development compatibility

Preset slots changed from 1–256 to 0–255 in 0.1.5. Embedded version-1 bank data migrates automatically. If you used an earlier development build, reduce the slot argument in existing numeric preset messages by one. Channel and operator numbering remains 1-based; `ch 0` broadcasts a complete message.
