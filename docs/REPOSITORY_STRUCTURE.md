# genmddj.soundchips — host organization

The project name is `genmddj.soundchips`. The Max object names remain `genmddj.ym2612~` and `genmddj.sn76489~`.

## Recommendation

Keep one source repository for the sound-chip project, separate from the tracker/player, and produce separate installable packages for Max and SuperCollider. This is a proposed organization for the SuperCollider work; only the Max implementation exists today.

```text
genmddj.soundchips/
  core/                    Chip emulation, rendering, parameter encoding
  hosts/
    max/                   Max adapter, help, examples, package metadata
    supercollider/         Server UGens, language classes, help, examples
  tests/                   Shared chip/control tests and host-specific checks
  docs/                    Shared parameter definitions and host differences
```

The existing `src/` layout has not yet been moved into this proposed structure. Refactor it when adding the SuperCollider adapter so the current Max build remains usable during that work.

Share the native cores, reconstruction, PAL/NTSC definitions, nearest-frequency encoders, PIANO1 data, output ordering and meaningful parameter ranges. Keep SDK dependencies, allocation, host scheduling, messaging and packaging in their host adapters. The current engine's Max-oriented queue and file-command parser need review before reuse in a SuperCollider real-time callback; they are not automatically the SuperCollider interface.

For SuperCollider, expose an idiomatic UGen interface and supporting language classes. It need not imitate Max's `ch` messages or mutable inlet routing. The official [Writing Unit Generators guide](https://docs.supercollider.online/Guides/WritingUGens.html) describes the separation between server plugin code and `.sc` language classes. Agree on that interface before implementing it.

## Releases

- One source version for both hosts, with explicit supported-host versions.
- Separate Max and SuperCollider downloads; each includes only its own runtime dependencies, documentation and examples.
- Shared regression tests plus host-specific load/audio tests.
- A chip-core correction should be implemented once and tested in both adapters.

Separate repositories would make sense later if ownership, licensing or release schedules diverge significantly. If that happens, retain a separately versioned common core dependency rather than copying the emulation code into each repository.

Source repository: [little-scale/genmddj.soundchips](https://github.com/little-scale/genmddj.soundchips).
