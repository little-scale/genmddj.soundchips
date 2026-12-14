# genmddj.soundchips 0.1.8

**Initial prerelease — active development.** Message names and preset behavior may evolve before 1.0. The first public version retains the tested development version number, 0.1.8.

The GENMDDJ sound-chip project, with two playable Max 9 externals, a separate GMI preset reader, and SuperCollider support planned. macOS universal Max binaries include Apple silicon and Intel.

[Downloads](https://github.com/little-scale/genmddj.soundchips/releases) · [Release notes](docs/releases/v0.1.8.md) · [Report an issue](https://github.com/little-scale/genmddj.soundchips/issues)

| Object | Inputs by default | Audio outputs |
|---|---|---|
| `genmddj.ym2612~` | Selected frequency, gate, DAC audio | Stereo mix + six channel stereo pairs (14) |
| `genmddj.sn76489~` | Selected tone frequency, attenuation | Mono mix + three tones + noise (5) |

Both default to **PAL**. The YM starts with GENMDDJ **PIANO1** on all six channels, gates off. Its mixed stereo pair uses **YM2612 ladder character**; channel pairs are clean. The PSG uses the **Genesis** behavior from the existing core.

## Install and play

1. Download `genmddj.soundchips-max-0.1.8-macOS-universal.zip` from Releases (not GitHub's source-code ZIP). Unzip it and place the complete `genmddj.soundchips` folder in `~/Documents/Max 9/Packages/`.
2. Restart Max if these objects were already loaded. Max retains native external code in memory.
3. Open a chip's `.maxhelp` in the package's `help` folder. Set listening gain to **0.05**, enable audio, and click the play/unmute message.

Requires Max 9 on macOS 11 or later. Live checks used Max 9.1.4 on Apple silicon; Intel binaries are built but have not been exercised in an Intel Max session. The package is locally ad-hoc signed and is not notarized. Windows binaries and SuperCollider plugins are not included. Keep the supplied `.gmi` files and folders with the externals so automatic preset discovery works.

If an updated object still reports an older version, restart Max and check for duplicate copies in its search path. Send `info` to either chip object to see its loaded version. Do not remove an existing package containing your own presets without first keeping a copy of those files.

## Quick messages

Send these separately to the left inlet of `genmddj.ym2612~`:

```text
ch 1
freq 440.
trigger
op 2 tl 40
gate 0
```

`ch 1` selects the shared inputs. `ch 2 freq 330.` addresses channel 2 without changing selection. A frequency change never starts a note. `trigger` explicitly retriggers; `gate 1` only changes a low gate to high.

For `genmddj.sn76489~`:

```text
ch 1
freq 330.
attenuation 4
attenuation 15
```

Attenuation 0 is loudest; 15 is mute. Arbitrary frequencies, including signals, map to the closest available chip frequency. The chip's pitch and parameter steps remain audible.

```text
region pal
region ntsc
info
```

`info` prints requested/achieved pitches and diagnostics to the Max Console. Use `@region ntsc` at creation to override the PAL default.

## GENMDDJ instruments

The YM loads **32 factory `.gmi` files** from `presets/ym2612/factory` into its own **256-slot bank, numbered 0–255**. PIANO1 is slot 0. The factory bank is editable on disk and is no longer compiled into the external.

```text
preset 0 0
preset 2 6
importpreset 33 "bass.gmi"
preset 0 33
storepreset 2 34
exportpreset 34 "/tmp/my-instrument.gmi"
presetlist
readbank "/full/path/to/my-bank"
reloadbank
readbank factory
```

`preset channel slot` recalls one voice, or all six with channel 0. Recall preserves each channel’s current panning, pitches and velocities without retriggering. Saving the Max patch embeds the bank and each channel's edited instrument, so imported files are not needed when reopening.

Folder GMI files load in natural alphanumeric order into consecutive slots from 0. Loads replace the bank after validating every file; playing voices keep their sound until recall. Saved patches use their embedded bank until an explicit reload.

**Upgrading from 0.1.4:** saved banks migrate automatically; reduce the slot argument in existing numeric preset messages by one. Channel numbers remain unchanged.

Open `examples/instrument-bank.maxpat` or see [factory slot numbers](docs/FACTORY_INSTRUMENTS.md). GENMDDJ FM patches carry per-operator AM and SSG-EG (off or shapes 8–F) through import, recall and export. Older patches turn SSG-EG off. Tracker metadata is retained but not played.

## GMI files into sliders

Use **`genmddj.gmi`** (no tilde) to read a preset into your Max controls. On creation it automatically loads `.gmi` files alongside the external in the package's **externals folder**, in natural alphanumeric order starting at slot 0. The package includes 32 factory files there. Send `preset 0` to output the first instrument, `presetlist` to list slots, or `reloadbank` to rescan after file changes. No parameters are output until you select a preset.

`read` still opens a file chooser, and `read "/full/path/instrument.gmi"` reads an individual file; `bang` repeats the last selected instrument. The left outlet sends named integer lists such as `multiple 1 2 1 1`, with operators ordered 1–4. The right outlet sends name, path, status and bank listings. Pan is omitted.

Connect `route multiple detune tl ...` to `prepend setlist` and four-slider multisliders to populate them silently. Open `examples/gmi-controls.maxpat` for a complete editor with an APPLY button. See [GMI reader messages and ranges](docs/GMI_READER.md). The reader is independent of the audio objects and does not itself play or change a sound.

## One patch across all voices

Use `ch 0` before a complete command to edit all channels together:

```text
ch 0 algorithm 4
ch 0 op 1 tl 40
ch 0 op 4 release 8
```

These patch edits retain each voice's independent MIDI pitch and velocity. The selected channel stays unchanged; subsequent messages keep their usual routing. `ch 0` by itself does not select a broadcast mode. The MIDI example includes shared patch controls.

## MIDI notes

For the YM, send `midinote channel pitch velocity`, for example `midinote 1 60 100`. Velocity 0 releases the matching note. Velocity 127 preserves the patch; lower velocities add attenuation to the current algorithm's carriers while retaining the original TL settings.

Open `examples/midi-notes.maxpat` for six-voice MIDI input through `poly 6 1`, or click its messages to compare velocities. Pitch is already a MIDI note number; no `mtof` is needed. See the controls reference for signal priority and note-off behavior.

## Signals and separate voices

Global settings are also **native Max attributes**: use the Inspector, connect an `attrui`, or save them with your patch. For example, `attrui @attr region` controls PAL/NTSC. Open `examples/global-attributes.maxpat` for all global controls. Attribute edits are readable immediately with DSP off; connected signals retain playback priority.

All inlets accept floats, ints and signals. Named messages go to the left inlet. Connected signals take priority over scalar values for their assigned parameter.

```text
genmddj.ym2612~ @signals ch1.freq ch2.freq ch1.gate
genmddj.sn76489~ @signals tone1.freq tone2.freq noise.attenuation
```

`@signals` replaces the default inlet list. Names without an explicit channel follow `ch`; fixed names address that voice directly. See the editable independent-modulation and DAC examples.

## PSG envelopes

Optional attack–hold–release envelopes cover all four PSG channels, default off:

```text
ch 1 attenuation 4
ch 1 env.enable 1
ch 1 env.attack 20
ch 1 env.hold 100
ch 1 env.release 250
ch 1 trigger
```

Times are milliseconds. Gate-off releases early; `ch 0` sets all envelopes together. The envelopes use native 2 dB attenuation steps, and their settings save with the Max patch. Open `examples/psg-envelopes.maxpat`.

## Reference

- [Complete controls and timing](docs/PARAMETERS.md)
- [Validation and current limits](docs/VALIDATION.md)
- [Licensing and attribution](THIRD_PARTY.md)
- [Proposed shared Max / SuperCollider repository structure](docs/REPOSITORY_STRUCTURE.md)

`DESIGN.md` preserves the historical discussion draft; the current interface is documented above and in the controls reference. `SOURCE_SNAPSHOT.json` pins the unchanged native chip sources and PIANO1 record. This repository is developed separately from [GENMDDJ](https://github.com/little-scale/genmddj), with its chip implementation in `src/` and the pinned upstream snapshot in `reference/`. It does not include the tracker/player scheduler.

## Build from the source workspace

Requires CMake 3.20 or later, Python 3 and Apple's command-line developer tools. The pinned Max SDK support files are included; no submodule setup is needed.

```sh
bash scripts/build_macos.sh
bash scripts/package_macos.sh
```

The first command builds both architectures, runs native-core and wrapper-engine tests, signs the bundles, and generates help/examples. The second creates the distributable package and ZIP in `dist/`.

`python3 scripts/check_release.py --source-only` validates versions, source hashes and generated patches. The packaging script validates the archive and writes its SHA-256 checksum. See [contributing](CONTRIBUTING.md), [release preparation](docs/RELEASING.md), and [changes](CHANGELOG.md).
