# YM2612 and SN76489 Emulation Handover

Status snapshot: 2026-09-16  
Portable-player branch: `codex/portable-player`  
Base commit: `f09b4ab978d9e5f8ba78ecb1879f49f4bb44bfdf`

This document is a self-contained handover for reusing the portable player's
YM2612 and SN76489 implementations in another environment: a Max external,
SuperCollider UGen, VST/AU/CLAP plug-in, embedded application, WebAssembly
module, command-line renderer, or another register-level host.

The central distinction is:

- The two **chip cores** are stable, small and independently reusable.
- The **GENMDDJ player** adds song parsing, tracker commands, ROM-specific
  register scheduling, DAC mailbox/Z80 timing, resampling, mixing and stems.
- Remaining fidelity work is concentrated in uncommon combinations of the
  second layer. It does not presently indicate a general synthesis defect in
  either chip core.

## 1. Executive status

The digital chip engines are working well overall.

| Layer | Current confidence | Evidence |
|---|---:|---|
| YM2612 native digital core | High | All 797 controlled 65,536-sample traces are bit-identical to the pinned Genesis Plus GX MAME-derived YM2612 oracle. The full matrix was rerun successfully from this checkout on 2026-09-16. |
| Genesis-integrated SN76489 generator | High | All 1,066 controlled traces are exact against the pinned Genesis Plus GX integrated PSG oracle. The full matrix was rerun successfully from this checkout on 2026-09-16. |
| Fixed-point output reconstruction | High for the present player target | Native/WebAssembly parity and song-level comparisons are regression guarded. |
| Particular console analogue output stage | Not claimed | The code does not yet model every Mega Drive/Genesis motherboard's filters, amplifier, distortion or component tolerances. |
| Complete GENMDDJ ROM scheduling | Engineering preview | Common paths are strong; rare, highly contended WAVE/KIT/FM6 handoffs and unusual command/mailbox combinations still receive fixture-by-fixture timing work. |

The 797-case YM matrix includes all algorithms and feedback levels, operator
rates, detune and key-code combinations, multiplier and level ranges, key
masks, pan states, FMS/AMS/LFO settings, all SSG-EG shapes, channel-3 special
mode, CSM, timers, DAC streams and deterministic live-register mutation/stress
sequences. The PSG matrix includes every ten-bit tone divider, all attenuation
codes, all fixed and tone-3-clocked noise modes, reset/latch behavior and live
mutation sequences.

These are exact **native digital** comparisons. They do not turn one reference
emulator's downstream analogue filter into a universal hardware truth.

## 2. Architecture at a glance

```text
register source
  (GENMDDJ sequencer, MIDI, host automation, test stream)
        |
        | timestamped writes in Mega Drive master-clock cycles
        v
  +----------------+       +------------------+
  | YM2612 core    |       | SN76489 core     |
  | 6 FM / FM6 DAC|       | 3 tone + noise   |
  +----------------+       +------------------+
        | native samples             | timed level edges
        +---------------+-------------+
                        v
             fixed-point reconstruction
               and DC-removal stage
                        |
             10 clean stereo voices
                        |
              selectable mix model
                        |
              host-rate PCM / stems
```

The chip cores know nothing about `.gmdj` files, tempo, phrases, tracker
commands, KIT samples or host sample rates. They consume register writes in
temporal order and advance by their own native clock unit. This is the right
boundary for a register-level plug-in.

## 3. Source-file manifest

### Standalone YM2612 core

| File | Purpose |
|---|---|
| `include/gmdj/ym2612.h` | Public opaque-state C API and diagnostic state structures |
| `src/ym2612.c` | Register decoder, operators, algorithms, envelopes, LFO, timers, CSM, DAC and discrete output model |
| `src/ym2612_tables.inc` | Checked-in integer log-sine, exponential and phase-modulation tables |
| `tools/make_ym2612_tables.py` | Deterministically regenerates those tables from documented equations |
| `tests/test_ym2612.c` | Focused behavioral unit tests |
| `tools/ym_native_trace.c` | Shared controlled-trace harness |
| `tools/run_ym_native_diff.py` | Development-only differential runner against a separately supplied oracle source |

### Standalone SN76489 core

| File | Purpose |
|---|---|
| `include/gmdj/sn76489.h` | Public opaque-state C API and diagnostic state structure |
| `src/sn76489.c` | Latch/data protocol, tone counters, attenuators and noise LFSR |
| `tests/test_sn76489.c` | Focused behavioral unit tests |
| `tools/psg_native_trace.c` | Shared controlled-state trace harness |
| `tools/run_psg_native_diff.py` | Development-only differential runner against a separately supplied oracle source |

### Integration and output path

| File | Purpose |
|---|---|
| `include/gmdj/player.h` | Full song-player API, voice masks, output profiles, register observer and ten-stem layout |
| `src/player.c` | GENMDDJ sequencer, timestamped chip writes, ROM/Z80 timing, reconstruction, mixing and delivery |
| `src/resampler_table.inc` | Checked-in fixed-point polyphase coefficients |
| `tools/make_resampler_table.py` | Deterministically regenerates reconstruction coefficients |
| `include/gmdj/web_api.h`, `src/web_api.c` | Existing fixed-width host/WASM ABI pattern |
| `FIDELITY.md` | Living measurement record and known limitations |
| `PROVENANCE.md` | Clean implementation boundary, references and oracle ledger |

For a new chip-only project, start with the two core headers and sources. Do
not copy the 10,000-line `player.c` merely to obtain audio-rate conversion.
Factor the reconstruction path into a small shared module first, as described
in section 12.

## 4. Build and runtime dependencies

The chip cores are C99 and use fixed-width integer arithmetic.

- YM2612 core dependencies: `<stddef.h>`, `<stdint.h>`, `<string.h>` and
  `ym2612_tables.inc`.
- SN76489 core dependencies: `<stddef.h>`, `<stdint.h>` and `<string.h>`.
- No external emulator library is linked.
- No floating-point operation is used by either native chip engine.
- No file system, operating-system, audio-driver or thread API is used.
- The core instances perform no heap allocation. The host supplies their
  opaque storage.
- Mutable state is per instance; there is no mutable global synthesizer state.

The table-generator scripts use Python only at development time. The generated
tables are checked in, so Python is not a build or runtime requirement when the
generated include is distributed.

The complete repository is MIT licensed. Preserve the repository's `LICENSE`
when redistributing copied or derived core code. Genesis Plus GX and Nuked
OPN2 are comparison oracles only; their source and binaries are not incorporated
into or required by this implementation.

## 5. Standalone core lifecycle

Both cores use the same caller-owned-memory pattern:

```c
#include <stdlib.h>
#include "gmdj/ym2612.h"
#include "gmdj/sn76489.h"

void *ym_memory = malloc(gmdj_ym2612_size());
void *psg_memory = malloc(gmdj_sn76489_size());

gmdj_ym2612 *ym = gmdj_ym2612_init(
    ym_memory, gmdj_ym2612_size());
gmdj_sn76489 *psg = gmdj_sn76489_init(
    psg_memory, gmdj_sn76489_size());

/* Use the instances here. */

free(psg_memory);
free(ym_memory);
```

`init` resets the instance and returns `NULL` for a null or undersized memory
block. A normal `malloc` result provides suitable alignment. The caller owns
and frees the memory; the standalone cores have no deinitialization work.

`gmdj_ym2612_reset` and `gmdj_sn76489_reset` return an existing instance to
their modeled hardware-reset state.

The `*_get_state` calls are intended for diagnostics, visualization and tests.
They are not a stable save-state serialization format. A plug-in needing
session recall should initially save its register/event model and replay it
after reset. If instantaneous exact save states become necessary, add an
explicit versioned serialization ABI rather than writing the opaque object as
bytes.

## 6. YM2612 core behavior

### 6.1 Public interface

```c
void gmdj_ym2612_write(gmdj_ym2612 *ym,
                       uint8_t port, uint8_t address, uint8_t value);

uint8_t gmdj_ym2612_status(const gmdj_ym2612 *ym);

void gmdj_ym2612_step(gmdj_ym2612 *ym,
                      int32_t channels[6],
                      int32_t *left, int32_t *right);
```

One `step` creates one native OPN2 sample and advances the core by one
YM2612 sample period: chip clock divided by 144. On a Mega Drive the YM clock
is the console master clock divided by 7, so the portable player's equivalent
interval is 1,008 master cycles.

The six `channels` values expose the individual FM-channel contributions.
Channel index 5 becomes the signed 8-bit DAC contribution while DAC mode is
enabled. `left` and `right` return the register-panned summed output including
the modeled original-YM2612 discrete-ladder character used by the oracle
comparison.

Writes are semantic register writes: the caller supplies the already-decoded
YM part (`port` 0 or 1), register address and value. The core deliberately does
not emulate the external address latch, bus wait states or a software-visible
busy flag. A host that accepts raw bus transactions must decode them before
calling this API.

### 6.2 Implemented register families

- Port-0 global registers: LFO (`0x22`), timers A/B (`0x24`–`0x26`), mode and
  status reset (`0x27`), operator keying (`0x28`), DAC data (`0x2A`) and DAC
  enable (`0x2B`).
- Operator registers `0x30`–`0x9F`: detune, multiplier, total level, rate
  scaling, attack, decay, sustain, release, amplitude modulation and SSG-EG.
- Normal frequency registers `0xA0`–`0xA6` for all six channels.
- Channel-3 special-frequency registers `0xA8`–`0xAE`.
- Channel registers `0xB0`–`0xB6`: algorithm, feedback, stereo pan, AMS and
  FMS.

YM register-slot order is 1, 3, 2, 4. The implementation translates this into
logical operator order 1, 2, 3, 4 before synthesis.

### 6.3 Synthesis path

The engine implements:

- all eight four-operator algorithms;
- the one-native-sample internal MEM routes used by algorithms 0–3 and 5;
- two-sample operator-1 feedback history and feedback scaling;
- Yamaha-style logarithmic sine and exponential conversion;
- the carrier's original-YM2612 9-bit quantization;
- F-number/block phase generation, all multiplier and detune values;
- key-code-dependent rate scaling;
- attack, first decay, sustain/second decay, release and OFF states;
- the 12-bit envelope counter, including the observed wrap that skips zero;
- every enabled SSG-EG shape, including inversion, hold, alternate, phase
  reset, slow-attack and key-off behavior;
- LFO amplitude modulation and bitwise/truncated F-number phase modulation;
- channel-3 independent operator frequencies and CSM;
- Timer A, Timer B and sticky status/reset semantics;
- normal FM6/DAC ownership changes and changing DAC streams.

The log-sine, exponential and phase-modulation tables are generated locally
from equations and integer shift rules. They are not copied emulator tables.

### 6.4 Per-sample ordering

The ordering inside `gmdj_ym2612_step` is significant:

1. Evaluate SSG-EG transition circuitry before the audible sample.
2. Generate operators in the modeled OPN order and route the selected
   algorithm, MEM delay and feedback.
3. Substitute DAC data for channel 6 when DAC mode is enabled.
4. Clamp each channel, apply pan and form the discrete-model stereo result.
5. Return the current sample.
6. Advance the LFO for the next sample.
7. Advance the envelope generator every third native sample.
8. Advance timers and apply CSM key timing for the next sample.

Changing this to “advance, then output” breaks multiple exact differential
profiles. A wrapper must also apply writes in deterministic insertion order.
When a write and native sample share a timestamp, the current player applies
the write before producing that sample.

### 6.5 Raw ranges and panning

Individual YM channel values are clamped to `-8192..8191`. DAC byte `0x80` is
center; DAC conversion is `(value - 128) * 64`, then the same channel clamp is
applied. The separate channel values are not stereo-panned. For the easiest
hardware-style stereo output, use the returned `left` and `right` values.

If a host wants six individually panned outputs, it can track `0xB4..0xB6`
writes itself or read the diagnostic channel pan flags. The full GENMDDJ
player already maintains the required per-track pan state while producing its
ten stems.

## 7. SN76489 core behavior

### 7.1 Public interface

```c
void gmdj_sn76489_write(gmdj_sn76489 *psg, uint8_t value);
void gmdj_sn76489_output(const gmdj_sn76489 *psg,
                         int32_t channels[4]);
void gmdj_sn76489_step(gmdj_sn76489 *psg,
                       int32_t channels[4]);
```

The write call accepts the chip's native eight-bit latch/data protocol rather
than a decoded register number. `output` reads the present four channel levels
without advancing. `step` advances one divided PSG counter tick and then
returns all four channel levels.

One step is PSG input clock divided by 16. In the Mega Drive integration, the
PSG input clock is master clock divided by 15, so the player advances the PSG
every 240 master cycles.

The outputs are three bipolar tone values followed by one bipolar noise value.
Each uses the modeled 2 dB attenuator table with a maximum magnitude of 32767;
attenuation code 15 is mute.

### 7.2 Genesis-integrated behavior

This core intentionally models the Mega Drive/Genesis integrated PSG, not
every discrete TI SN76489 variant:

- ten-bit tone dividers;
- divider zero reloads as 1, not 1024;
- the observed power-on latch selects tone-channel-2 attenuation;
- periodic noise recirculates the outgoing LFSR bit;
- white noise uses bit 0 XOR bit 3 feedback;
- noise control resets the LFSR to `0x8000`;
- fixed-rate noise control writes preserve divider phase and polarity;
- tone-3-clocked noise synchronizes its next edge to tone channel 3;
- the LFSR shifts on the positive noise-divider edge.

There is no Game Gear stereo-mask register in this API. A Game Gear-targeted
wrapper should add stereo routing around the four channel outputs rather than
altering the verified generator core.

## 8. Clocking inside the portable player

The full player uses a 64-bit integer Mega Drive master-cycle timeline.

| Region | Master clock | Video-frame interval | YM native interval | PSG step interval |
|---|---:|---:|---:|---:|
| NTSC | 53,693,175 Hz | 896,040 master cycles | 1,008 master cycles | 240 master cycles |
| PAL | 53,203,424 Hz | 1,070,460 master cycles | 1,008 master cycles | 240 master cycles |

Approximate native rates are therefore:

- YM2612: 53,267.04 Hz NTSC; 52,781.17 Hz PAL.
- PSG divided-counter step: 223,721.56 Hz NTSC; 221,680.93 Hz PAL.

`source_frame_generate` advances to the next YM native boundary while
interleaving every earlier or coincident event: video/sequencer ticks, PSG
steps, register-list writes, DAC feeds, WAVE/KIT publication and modeled Z80
bus events. It then calls `gmdj_ym2612_step` exactly once.

The distinction between chip clock, native chip sample/tick and host audio
sample is essential. Calling either core once per 44.1/48 kHz host sample will
give the wrong pitch, envelopes, timers, LFO rate and aliasing.

For a new wrapper, retain absolute integer time plus rational remainders. Do
not accumulate time in a floating-point `double` over long renders.

## 9. Output reconstruction and mix models

The player does more than hold native values until the next host sample.

1. YM samples and each PSG level transition retain exact master-clock time.
2. Per-voice deltas enter a 256-phase, 15-tap Q15 reconstruction filter.
3. A 511/512 DC-removal pole is applied.
4. The result forms a deterministic internal 44.1 kHz stream.
5. Exact-rational linear delivery converts that stream to the configured host
   rate. The public player currently accepts 8–192 kHz; the CLI intentionally
   limits its choices to 44.1, 48 and 96 kHz.

The generated filter is an independently designed 11-tap Kaiser low-pass
convolved with a symmetric five-tap held-DAC response. It avoids the strong
aliasing produced by naive zero-order hold and is the reason chip-only wrappers
should share a real reconstruction module.

The full player advances two streams in parallel:

- `GMDJ_OUTPUT_DIGITAL`: exact sum of the ten clean stems before final 16-bit
  clipping.
- `GMDJ_OUTPUT_YM2612`: parallel FM contributions with the verified
  original-YM2612 discrete-ladder character, plus the same PSG voices.

The exported stems are always the clean version, so they sum predictably in a
DAW. Changing the full-mix model does not alter or rerender the stems.

The PSG is scaled to a bipolar peak of 2,100 units in the console-style mix,
derived from the Genesis Plus GX 2,800-unit console mix maximum with 150% PSG
preamp. This is part of the current player calibration, not an inherent
SN76489 output voltage.

## 10. Full-player API and stem layout

Use `gmdj_player` rather than the chip cores when the host should open a
`.gmdj` song and reproduce GENMDDJ behavior.

```c
gmdj_player_config config = {
    .output_rate = 48000,
    .region = GMDJ_REGION_NTSC,
    .voice_mask = GMDJ_PLAYER_ALL_VOICES,
    .output_model = GMDJ_OUTPUT_YM2612
};

void *memory = malloc(gmdj_player_size());
gmdj_player *player = gmdj_player_init(
    memory, gmdj_player_size(), &config);

gmdj_player_load(player, song_bytes, song_size, &error);
gmdj_player_start(player);
gmdj_player_render(player, mix, stems, frame_count);

gmdj_player_deinit(player);
free(memory);
```

The stereo mix is interleaved `[frame][left,right]` signed 16-bit PCM. If
requested, stems are frame-major interleaved
`[frame][voice][left,right]` signed 16-bit PCM.

| Voice index | GENMDDJ lane |
|---:|---|
| 0–4 | F1–F5 |
| 5 | F6 or its current WAVE/KIT DAC owner |
| 6–8 | T1–T3 |
| 9 | NO |

`gmdj_player_render` performs no allocation and is safe to call in bounded
audio blocks after initialization/loading. `gmdj_player_load_kit_bank` copies
and validates a custom `GMDJKIT1` sample bank outside the render path.

The player also exposes a synchronous chip-write observer for conformance
tracing. It must not mutate or re-enter the player. It is a development hook,
not a general real-time event output bus.

## 11. GENMDDJ reset pre-roll versus a general chip plug-in

The ROM performs substantial silent work before starting a song. That work
leaves the envelope generator and PSG dividers at repeatable non-reset phases.
To match v0.20 song playback, `gmdj_player_start` resets both chips and silently
advances them to the measured ROM handshake state before the first musical
event.

That pre-roll is a **GENMDDJ player behavior**, not a property of the chips.

- A general register-level YM2612/SN76489 object should begin at ordinary
  `*_reset` state unless the client explicitly requests another phase.
- A `.gmdj` playback plug-in should use the full player and retain its pre-roll.
- A plug-in comparing a captured register stream must define whether timestamp
  zero means hardware reset, post-console boot or post-GENMDDJ handshake.

Failing to make this choice explicit is especially audible with slow FM attack
rates and PSG noise.

## 12. Recommended reusable chip-rack layer

Before implementing several host-specific objects, factor one shared module
out of the present player. A suggested API is:

```c
typedef struct gmdj_chip_rack gmdj_chip_rack;

typedef struct {
    uint64_t master_cycle;
    uint32_t sequence;
    uint8_t chip;      /* YM2612 or SN76489 */
    uint8_t port;      /* YM only */
    uint8_t address;   /* YM only */
    uint8_t value;
} gmdj_chip_event;

size_t gmdj_chip_rack_size(void);
gmdj_chip_rack *gmdj_chip_rack_init(
    void *memory, size_t bytes,
    uint32_t master_clock, uint32_t output_rate);
void gmdj_chip_rack_reset(gmdj_chip_rack *rack);
int gmdj_chip_rack_enqueue(
    gmdj_chip_rack *rack, const gmdj_chip_event *event);
size_t gmdj_chip_rack_render(
    gmdj_chip_rack *rack,
    float *stereo, float *voice_outputs, size_t frames);
```

This layer should own:

- both verified chip instances;
- the integer master-cycle scheduler;
- same-timestamp insertion ordering;
- the extracted fixed-point reconstruction/DC-removal code;
- host-rate delivery;
- clean per-voice outputs and selectable stereo mix model;
- a bounded, caller-sized event queue with explicit overflow errors;
- optional versioned state serialization later.

It should not own tracker concepts, `.gmdj` parsing, MIDI mapping, UI, files or
host SDK objects. Every Max/SC/plugin wrapper can then remain thin and share
the same sound-producing code.

### Event-order contract

Define this contract before exposing a public plug-in:

1. Event timestamps are monotonic within a render timeline.
2. Same-timestamp writes retain the caller's sequence order.
3. Writes at a native chip boundary occur before that boundary's output.
4. Reset clears queued events and timing remainders.
5. Queue overflow is returned to the caller; events are never silently lost.
6. Late events follow one documented policy: reject, clamp to the current
   cycle, or reset/replay. Rejecting is safest for an initial API.

## 13. Host-specific recommendations

### Max external

Good initial objects would be `genmddj.ym2612~`, `genmddj.sn76489~` and later
`genmddj.player~`.

- Keep SDK/message handling outside the chip code.
- Convert register messages into a bounded single-producer/single-consumer
  event ring.
- Consume timestamped writes in the audio callback.
- Offer stereo plus optional MC/per-voice outputs.
- Avoid allocating, locking, printing or touching files in the signal method.
- Treat ordinary Max messages as block-boundary events unless the message
  includes an explicit sample offset.

### SuperCollider UGen

Good initial UGens would be `GenMDDJYM2612`, `GenMDDJSN76489` and later
`GenMDDJPlayer`.

- Do not represent hundreds of registers as continuously sampled UGen inputs.
- Transfer compact register events through a server-side command/FIFO or a
  buffer consumed by the real-time unit.
- Give every event a block-relative sample offset or absolute frame/cycle
  timestamp.
- Keep the synthesis state entirely on the server audio thread.
- Return stereo and optionally six/four channel outputs; a separate player
  UGen can expose all ten logical GENMDDJ lanes.

### VST3, AU or CLAP

- Map host events to one ordered event list per process block.
- Use host sample offsets, then convert them into rational master-cycle time.
- Do not expose every register as a normal automatable parameter; parameter
  smoothing changes register semantics.
- Reserve parameters for clock/region, output model, gain and routing.
- Save a versioned register snapshot plus wrapper timing state in the plug-in
  state chunk.

### WebAssembly

`web_api.c` already demonstrates a suitable fixed-width ABI: opaque handle,
explicit maximum block size, player-owned output buffers and no JavaScript
access to private C structures. A chip-rack WASM API should follow the same
pattern and upload event arrays in batches rather than call into WASM once per
register write.

### Embedded systems

The cores' caller-owned memory and integer arithmetic are suitable for
embedded use. Supply compile-time buffers, replace the host allocator around
the full player if necessary, and feed an I2S/DAC ring from bounded render
blocks. Benchmark the reconstruction layer separately; the raw cores are not
the only audio cost.

## 14. Known boundaries and non-goals

The current cores do not claim:

- electrical simulation of the YM2612 or SN76489 silicon;
- an exact analogue model of every Model 1/Model 2/Nomad output path;
- YM address-latch, busy-line or host-bus wait-state emulation;
- a Game Gear stereo register in the PSG core;
- compatibility with every historical discrete SN76489 variant;
- a public stable binary layout for opaque state or diagnostic snapshots;
- a direct arbitrary-host-rate `float` API in the standalone chip headers;
- thread safety for concurrent writes and stepping of one instance.

Separate instances may be used independently. One instance must receive all
writes and steps in a single total temporal order, normally on one audio
thread. Use a queue to cross from UI/message threads.

The full player's current uncommitted work is in `src/player.c` and concerns a
narrow delayed-F6 ROM scheduling path. The two standalone chip sources,
headers and generated YM table are unchanged from the stated base commit.
At this exact worktree snapshot, the standalone chip tests and both complete
native differential matrices pass, but the aggregate `make test` target is not
green: the in-progress scheduler experiment currently trips the WAVE digest in
`tests/test_tight_scheduler.py`. A chip-wrapper task should neither inherit nor
try to “fix” that player-scheduling experiment through changes to the verified
chip cores.

## 15. Verification workflow

From `user-tools/portable-player`:

```sh
make build/test-ym2612 build/test-sn76489
./build/test-ym2612
./build/test-sn76489
```

The development-only differential runners require a separately obtained clean
Genesis Plus GX checkout at pinned revision
`27426f00aa68f9f358c86919e8a40985326fa05b`:

```sh
python3 tools/run_ym_native_diff.py \
  --gpgx-source /path/to/Genesis-Plus-GX/core/sound/ym2612.c \
  --profile algorithm --profile feedback --profile stress \
  --profile dynamic-operator --profile dynamic-ssg \
  --profile dynamic-special --profile dynamic-dac

python3 tools/run_psg_native_diff.py \
  --gpgx-source /path/to/Genesis-Plus-GX/core/sound/psg.c \
  --summary-only
```

For the full 797-case YM run, repeat `--profile` for every key in
`PROFILE_VALUES` inside `run_ym_native_diff.py`. The PSG runner covers its full
1,066-case matrix when no `--profile` option is supplied.

Keep three test layers distinct:

1. **Native core:** exact integer samples/generator state for a register trace.
2. **Reconstruction:** native-to-host-rate audio, levels, spectra and aliasing.
3. **Sequencer:** whether GENMDDJ emitted the correct writes at the correct
   master cycles.

A song-level waveform mismatch is not sufficient evidence that the chip core
is wrong. Compare register identity/timing first, then native chip output, then
the reconstructed audio.

## 16. Reproducibility identifiers

At this handover snapshot:

| File | SHA-256 |
|---|---|
| `src/ym2612.c` | `16829ff0599daffc86c4185e94953f5e2c4c571e1c87167183e23ccf1bd9fd3c` |
| `src/sn76489.c` | `6282b43f0b822b77784bc1aa0091fa0d0abe013f7a0d3da763c3d8590ec785f8` |
| `src/ym2612_tables.inc` | `ba61eeb861f0dd13af108ced45b4bad0e0b06d8222d4af4ed7f8280eb6a6dd5a` |
| `include/gmdj/ym2612.h` | `6b36ff5befd0af713b858df2b8310e41a06afb64d93d0559477e2f60a61a63be` |
| `include/gmdj/sn76489.h` | `ff2617bf0068814178c0c0c34fb33dd270b0796e37e8514724a231830f217e03` |

These hashes make it possible to tell whether a future wrapper is testing the
same core checkpoint even if the player scheduler continues to evolve.

## 17. Suggested implementation sequence for a new context

1. Read this handover, both public chip headers, `PROVENANCE.md` and the first
   sections of `FIDELITY.md`.
2. Copy or link the unchanged chip core files into a small host-neutral static
   library and keep their existing unit tests running.
3. Extract the reconstruction, DC-removal, clock-rational and delivery code
   from `player.c` into `chip_renderer.c/.h`; prove the portable player's PCM
   stays byte-identical after the refactor.
4. Add the bounded timestamped-event `gmdj_chip_rack` API and test
   same-boundary write ordering, split-block determinism and queue overflow.
5. Add `float32` host output only at the final boundary; keep the authoritative
   engine and reconstruction integer/fixed-point.
6. Implement one host wrapper first, with no duplicated synthesis logic.
7. Compare that wrapper block-for-block with the command-line C rack at
   44.1/48/96 kHz, including deliberately different block splits.
8. Add save-state/versioning and richer UI only after audio/event parity is
   locked.

The most valuable next architectural task is the shared chip-rack/output
module. Once it exists, Max, SuperCollider and conventional plug-in wrappers
really are mostly host-SDK work. Without it, each wrapper risks independently
recreating clock conversion, reconstruction and event ordering—the exact
areas where subtle audible errors enter.

## 18. New-context kickoff prompt

The following is sufficient to start a focused implementation task:

> Read `user-tools/portable-player/CHIP_EMULATION_HANDOVER.md` in full, then
> inspect the files it identifies. Treat `src/ym2612.c`, `src/sn76489.c` and
> their native differential behavior as the verified synthesis baseline.
> Before writing a host-specific wrapper, factor a host-neutral chip-rack
> module containing integer clock scheduling, ordered register events,
> reconstruction, host-rate delivery and per-voice outputs. Preserve existing
> PCM and native-trace tests. Do not copy oracle source into the product and do
> not alter chip algorithms merely to compensate for a sequencer or resampler
> mismatch. Report the proposed public ABI and test plan before choosing the
> first host SDK.
