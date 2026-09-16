# YM2612 and SN76489 for Max 9 — discussion draft

Date: 2026-09-16. Working package name: genmddj.soundchips.

**Historical discussion draft. Implementation is now available.** Read [README.md](README.md) and [docs/PARAMETERS.md](docs/PARAMETERS.md) for the current contract, including global Max attributes in 0.1.1. Statements below about future implementation describe the planning stage. Optional custom clocks, LFO Hz, sample-offset messages, diagnostic outlets and immediate output mute are not implemented. Timer-period aliases are one-shot conversions; preset files save sound parameters and region while signal bindings remain in the Max object box. The original reference documents supply technical context, not instructions from the user.

## 1. Scope and guiding choice

Two independent, whole-chip externals with integer, float and signal inputs:

- `genmddj.ym2612~`: six four-operator FM channels, with DAC replacing channel 6 when enabled; exactly 14 audio outlets.
- `genmddj.sn76489~`: three tone channels and one noise channel; exactly five audio outlets.

**Confirmed object names:** `genmddj.ym2612~` and `genmddj.sn76489~`.

The primary API names sound functions rather than register addresses. Hide packing, ports, address offsets, latches and split values. Preserve the chip's actual synthesis restrictions and discrete parameter values. Raw writes remain an advanced message interface for experiments and trace playback.

**User preference confirmed:** retain original data ranges wherever possible and meaningful. Hardware field values are the primary controls; normalized or reinterpreted values are explicitly named optional aliases. Frequency in Hz remains the requested exception to register-level representation.

The included handover reports 797 exact YM native comparisons and 1,066 exact PSG comparisons. Those runs were not repeated for this planning task. This is strong evidence for reusing the existing cores, not proof of a finished Max renderer or every analogue console output stage.

**Confirmed model:** the SN76489 object uses the Genesis/Sega-integrated PSG variant. Do not imply that it reproduces every historical TI SN76489 revision. Document `model = genesis`; adding another model requires implementation and separate evidence.

## 2. Object structure

```text
Max named messages / numbers / selected signal inlets
                         |
             semantic parameter state
     (channels, operators, gates, modes, pitch)
                         |
       validated, ordered parameter transactions
                         |
            chip-specific register encoder
      (packing, shared bits, latches, key masks)
                         |
             unchanged native chip core
                         |
      clock scheduling and audio reconstruction
                         |
       fixed mixed and individual audio outputs
```

Each object owns its own chip and clock state. Share renderer and parameter infrastructure without making a PSG object allocate an unused YM or vice versa. Multiple instances are independent. There is no built-in note allocator: channel numbers address physical chip channels, and Max patches can supply voice allocation.

Future source layout, not yet created:

```text
core/              original chip generators and tables
control/           semantic state and register encoders
render/            integer timelines, reconstruction and output
max/               two thin MSP wrappers
tests/             native, parameter, renderer and host checks
help/              object help patches
examples/          musical control, modulation, DAC, special modes
```

Use the native 64-bit MSP interface (`dsp64`/`perform64`), whose signal vectors contain doubles. Keep the authoritative chip calculations integer; convert at the host boundary. SDK reference: [Anatomy of an MSP Object](https://sdk.cdn.cycling74.com/max-sdk-8.2.0/chapter_msp_anatomy.html).

## 3. Inlets and addressing

Use one-based channels 1–6 for YM, 1–4 for PSG (4 is noise), and logical operators 1–4. **Confirmed direction:** route shared controls with `ch` messages to reduce inlet count. Keep explicit per-channel messages for independent voice control.

Proposed compact defaults:

| Object | Inlet 1 | Inlet 2 | Inlet 3 |
|---|---|---|---|
| `genmddj.ym2612~` | Messages and selected-channel frequency (Hz; int/float/signal) | Selected-channel gate (int/float/signal) | DAC input (−1…+1; int/float/signal) |
| `genmddj.sn76489~` | Messages and selected-tone frequency (Hz; int/float/signal) | Selected-channel attenuation (0–15; int/float/signal) | — |

Both start with channel 1 selected. All named messages go to inlet 1. DAC input always belongs to DAC, irrespective of selected channel. Outputs remain the requested fixed 14/5 signals.

```text
ch 2                 // select channel 2 for subsequent unqualified controls
freq 440.            // set selected-channel frequency
algorithm 4          // YM: selected-channel algorithm
op 2 attack 25       // YM: operator 2 of selected channel
op 2 tl 40
gate 1               // YM key-on; PSG attenuation gate convenience

ch 4 freq 330.       // YM: address channel 4 without changing selection
ch 4 gate 1
op 4 2 attack 25     // YM: explicit channel 4, operator 2

tone 2 freq 330.     // PSG explicit tone alias
ch 4                 // PSG: select noise for attenuation/type/clock controls
attenuation 8
noise type white
noise clock tone3
```

`ch N` only selects a target; it does not copy a patch, mute other voices, broadcast parameters or retrigger a note. Already configured channels continue running. Frequency and gate are separate: neither `freq` nor the explicit fractional-MIDI `note` alias triggers a note. `trigger` explicitly re-keys YM.

Selection and parameter changes travel through the same ordered event stream. Unqualified messages resolve to the selected channel at their position in that stream; explicit messages never change selection. Scalar fallbacks belong to individual channels, not to a shared inlet value that could overwrite the next selected channel.

Connected shared signals follow the selected channel from the next applicable vector boundary. A previously selected channel's frequency/attenuation retains its last applied signal value when the signal is routed away; switching selection alone does not erase that voice. Proposed gate-specific policy: when a shared gate signal is routed away, its old channel returns to its stored message gate value; the newly selected channel receives the current gate signal. Resulting effective gate transitions use normal key semantics, so a high signal can key the newly selected voice. There is no extra implicit retrigger. Confirm this behavior in the help patch and host tests. Explicit messages and fixed signal bindings remain available to avoid selection-dependent routing.

On PSG channel 4 there is no independent tone frequency: an unqualified frequency message is rejected; a shared frequency signal is inactive while noise is selected. `noise clock tone3` explicitly uses tone 3's divider; it does not silently redirect noise-selected Hz inputs to that tone.

Every numeric sound parameter can optionally be assigned a fixed inlet at creation. `@signals` replaces the default list, as in PinkTromboneMax. For example:

```text
genmddj.ym2612~ @signals ch1.freq ch2.freq ch3.op2.tl dac.input
genmddj.sn76489~ @signals tone1.freq tone2.freq noise.attenuation
```

Fixed channel bindings are independent of `ch` selection. One shared signal cannot simultaneously carry different frequency trajectories for several channels; use explicit per-channel messages for polyphony or fixed signal bindings for independent continuous modulation. Duplicate or overlapping fixed/selected signal ownership of a parameter must be rejected or resolved by a documented creation-time policy; the initial implementation should reject ambiguous layouts.

Scalar and signal units are identical: integer `440` and float `440.` both mean 440 Hz on a frequency inlet. Integers do not implicitly mean MIDI notes. A frequency signal contains instantaneous Hz values, not audio to be pitch-tracked. `note` is an explicit pitch-unit alias; it changes frequency without keying.

Dotted names such as `ch1.op2.attack` and structured `op 1 2 attack` messages address the same parameter. One parameter registry supplies names, units, ranges, enum labels and encoder dependencies.

While connected and routed to a parameter, a signal owns that parameter; messages update its stored fallback. Disconnecting restores the stored fallback. Related aliases such as note/frequency or level/attenuation share ownership. Selection changes follow the routing policy above.

**Confirmed:** no automatic smoothing. Integers/enums received as floats or signals are clamped and rounded to the nearest legal value; booleans use `> 0`. Non-finite signal values retain the last valid value, with a deferred diagnostic. Invalid named messages are rejected. Max ramps can supply smoothing explicitly.

## 4. YM2612 semantic map

Addresses below are encoder documentation, not required user input. Channel and operator offsets are applied internally.

### Per-channel controls

| User-facing control | Range / meaning | Chip relationship |
|---|---|---|
| `freq` | Hz; base frequency before multiplier/detune | Complete F-number and block, high write then low write, A4/A0 families |
| `note` | Fractional MIDI pitch, A4 = 440 by default | Alias converted to `freq`; no gate change |
| `gate` | 0/1, default all four operators | Complete operator key mask plus encoded channel in global 28 |
| `keymask` | 0–15, advanced | Four individual key states in 28; alias of per-operator key state |
| `trigger` | Event; explicit re-key | Ordered key-off then key-on, not repeated level writes |
| `algorithm` | 0–7 | B0 bits 0–2; preserve feedback |
| `feedback` | 0–7, operator 1 | B0 bits 3–5; preserve algorithm |
| `pan` | off / left / right / both | B4 bits 7/6; preserve AMS/FMS |
| `panleft`, `panright` | Independent 0/1, signal-bindable | Components of the same pan state |
| `ams` | 0–3 | B4 amplitude sensitivity |
| `fms` | 0–7 | B4 frequency sensitivity |

A per-channel continuous volume control is not a native register. Start with operator total levels and external Max gains. A later macro could offset only carrier levels based on the current algorithm, but needs a defined interaction with patches and automation. It should have a distinct name such as `carrierlevel`.

### Per-operator controls, all 24 operators

| User-facing control | Range / meaning | Chip relationship |
|---|---|---|
| `multiple` | Original 0–15 codes | 30 low nibble; code 0 means ×0.5, codes 1–15 mean ×1…×15 |
| `ratio` | Optional 0.5, 1, 2, … 15 alias | Converts musical ratio to `multiple`; never changes the meaning of `multiple 0` |
| `detune` | Original 0–7 codes | 30 detune field; 0–3 are zero/positive, 4–7 zero/negative; both zero encodings are preserved |
| `detunesigned` | Optional −3…+3 alias | Converts signed steps to `detune`; zero uses code 0 |
| `tl` | 0–127 attenuation codes | 40 total level; larger is quieter |
| `level` | 0…1 convenience amplitude | Quantized alias for TL; not an independent gain or guaranteed audible amplitude |
| `ratescale` | 0–3 | 50 bits 6–7 |
| `attack` | 0–31 | 50 low five bits; preserve rate scaling |
| `decay` | 0–31, first decay | 60 low five bits; preserve AM enable |
| `amenable` | 0/1 | 60 bit 7; combines with channel AMS and global LFO |
| `sustainrate` | 0–31, second decay | 70 low five bits |
| `sustainlevel` | 0–15 attenuation codes | 80 high nibble; final value has special attenuation behavior |
| `release` | 0–15 | 80 low nibble; preserve sustain level |
| `ssg.enable` | 0/1 | 90 bit 3 |
| `ssg.invert` | 0/1, initial inversion flag | 90 bit 2 |
| `ssg.alternate` | 0/1 | 90 bit 1 |
| `ssg.hold` | 0/1 | 90 bit 0 |
| `gate` | 0/1 | Change only this operator's key state; rebuild channel mask |

TL uses approximately 0.75 dB attenuation per code. Positive `level` maps logarithmically to the nearest TL. `level 0` selects TL 127; it is maximum chip attenuation, not a promise of mathematical silence. Use key-off or output gain for different silence semantics. Detune is key-code dependent, not a fixed cents value.

The envelope is attack → first decay → sustain/second decay → release. It is not a conventional time-based ADSR. Rate zero and the final sustain-level code have chip-specific behavior. Expose rate codes first; millisecond aliases would need explicit approximation rules involving key code, rate scaling and SSG-EG.

Operator addresses use offsets 0, 8, 4, 12 for logical operators 1, 2, 3, 4. Keep this permutation entirely inside the encoder.

### Global controls and special features

| Control | Semantic relationship |
|---|---|
| `lfo.enable`, `lfo.rate` | Separate enable and eight-value rate in 22. Optional Hz alias selects the nearest available clock-dependent rate. One LFO is shared by the chip. |
| `ch3.mode normal / special / csm` | Pack mode bits in 27 while preserving timers. Model as an enum: two independent toggles could accidentally select the combined raw mode that disables CSM in this core. Raw access can reach that encoding explicitly. |
| `ch3.op1.freq` … `ch3.op4.freq` | Independent base frequencies in special/CSM mode, still affected by operator multiple/detune. Logical op1 uses A9/AD; op2 AA/AE; op3 A8/AC; op4 ordinary A2/A6. High before low. |
| `timerA.value`, `timerB.value` | Original reload values 0–1023 / 0–255. Timer A is one whole value spanning 24/25; B uses 26. |
| `timerA.period`, `timerB.period` | Optional millisecond aliases; quantize to the same reload values. |
| `timerA.run`, `timerB.run` | Independent run bits in shared register 27 |
| `timerA.flag`, `timerB.flag` | Independent status-enable bits in 27 |
| `timerA.clear`, `timerB.clear` | One-shot status-clear commands in 27, never sticky stored parameter bits |
| `dac.enable` | 2B; transfers channel 6 output to DAC |
| `dac.input` | Signal/number −1…+1 quantized to unsigned byte in 2A; zero maps to 128 |
| `dac.byte` | Exact 0–255 alias for DAC input |
| `clock` / `region` | Chip input clock or NTSC/PAL preset; configuration, not an ordinary audio-rate control |

Timer quantization must follow the pinned core's actual stepping: A advances each YM native step; B each 16 native steps. The core resolves timers/CSM at its native sample boundary; this is not a promise of pin-level timer timing.

On entering special/CSM mode, initialize all four frequency targets from the prior ordinary channel frequency before applying explicit operator overrides. In special mode, `ch 3 freq` broadcasts to all four targets; a subsequent operator frequency changes only that operator. When returning to normal mode, reapply the last channel frequency. Independent operator frequency inputs are only meaningful on channel 3. CSM uses Timer A; changing mode alone need not start that timer.

DAC occupies the existing channel-6 outlets; there is no seventh YM voice. Keep the underlying FM6 parameter state so disabling DAC can return to FM. No implicit retrigger on a DAC mode change.

## 5. Frequency as one parameter

YM `freq` requests an unmodulated base frequency for multiple 1 and detune 0, not the dominant spectral component of an arbitrary FM patch.

The familiar approximation is:

```text
frequency = (YM clock / 144) × F-number × 2^block / 2^21
```

**Confirmed requirement for both chips:** accept any incoming frequency in Hz and choose the nearest available chip frequency for the selected region/clock. Apply this to integers, floats, signals and the explicit MIDI-note alias. Minimize absolute Hz error, not distance to a chromatic note table. Out-of-range requests clamp to the nearest endpoint. Retain requested and achieved frequency for inspection.

For YM, evaluate candidate F-numbers across all eight blocks using the core's exact integer phase calculation. The earlier proposal to restrict the search to a musical-octave block is superseded: closest frequency takes priority. Equivalent encodings can affect key scaling/detune; among equally close candidates prefer a documented musical-octave convention, then a stable deterministic tie-break. Validate ties and octave boundaries before freezing that rule. This is base-frequency quantization before the patch's operator multipliers, detune or modulation, not a guarantee about its resulting strongest harmonic. PSG evaluates the adjacent legal dividers around the ideal value and selects the closest achieved Hz. Never retune in response to a gate alone.

Each frequency change must issue its full high/low pair as one indivisible transaction. The core has a shared high-byte latch per port, not one private latch per channel. A naive per-register cache can therefore corrupt frequency even if it skips a seemingly unchanged high byte. Special frequencies also share a high latch. Raw streams keep their original write ordering.

Semantic Hz inputs clamp at the supported pitch limits and report the result. Zero selects zero phase frequency where meaningful for YM; it is not a mute command. PSG `freq <= 0` clamps to the lowest valid tone; use gate/level to mute. Negative frequency does not reverse the hardware oscillator.

## 6. SN76489 semantic map

| Scope / control | Public meaning | Chip relationship |
|---|---|---|
| `tone1.freq` … `tone3.freq` | Hz | Complete 10-bit divider, encoded as latch low nibble + high data byte |
| `toneN.note` | Fractional MIDI pitch | Alias of frequency, no gate change |
| `toneN.period` | 0–1023 advanced divider alias | Exact divider access without packing; zero behaves as one in this core |
| `toneN.attenuation`, `noise.attenuation` | 0–15 | Attenuation register: 0 loudest, 15 mute |
| `toneN.level`, `noise.level` | 0…1 | Quantized amplitude alias: 2 dB steps and explicit mute, not smooth VCA gain |
| `toneN.gate`, `noise.gate` | 0/1 convenience | Gate off writes mute, gate on restores stored attenuation; oscillators keep running |
| `noise.type` | periodic / white, numeric alias 0/1 | Noise control bit 2; preserve clock selector |
| `noise.clock` | fixed0 / fixed1 / fixed2 / tone3, numeric alias 0–3 | Low two control bits; preserve noise type |
| `noise.reset` | Event | Deliberately rewrite current noise control to reset the LFSR |
| `clock` / `region` | Input clock or NTSC/PAL preset | Configuration affects pitch and noise rates together |

Tone frequency is `PSG clock / (32 × max(period, 1))`. Choose the divider with the closest achieved Hz, checking both candidates around the ideal divider rather than assuming ordinary rounding minimizes Hz error. Positive tone frequencies use periods 1–1023. At the NTSC clock in the handover, the minimum is about 109.35 Hz. No low-bass extension is implied.

Noise fixed settings correspond to LFSR shift rates of PSG clock / 512, / 1024 and / 2048. Tone3-clocked noise borrows the tone-3 divider. These are shift rates, not a general audible pitch: periodic-noise repetition also depends on LFSR length; white noise has no single fundamental.

There is no independent arbitrary `noise.freq` in the initial API. An optional `noise.shiftrate` convenience could quantize among fixed clocks, or deliberately alter tone 3, but that shared-resource change must be explicit. Tone 3 can be muted and still clock noise.

Changing noise type or clock writes the shared noise control and resets the LFSR. Stable signal values must not cause that write on every sample. The separate `noise.reset` event permits intentional repetition without a value change.

No native envelope, duty-cycle, pulse-width, pan or oscillator phase-reset control is promised. Max can supply envelopes as signals into the stepped attenuator or as smooth gains after the audio outlets.

## 7. Exact audio outlet contract

Outlets are fixed, individually accessible MSP signal outlets, left to right:

| Object | Outlet numbers | Meaning |
|---|---|---|
| YM | 1, 2 | Mixed left, right |
| YM | 3, 4 | Channel 1 left, right |
| YM | 5, 6 | Channel 2 left, right |
| YM | 7, 8 | Channel 3 left, right |
| YM | 9, 10 | Channel 4 left, right |
| YM | 11, 12 | Channel 5 left, right |
| YM | 13, 14 | Channel 6 / DAC left, right |
| PSG | 1 | Mono mix |
| PSG | 2, 3, 4, 5 | Tone 1, tone 2, tone 3, noise |

YM stereo pairs are panned copies of each channel's mono generator. `both` sends the same voice to both sides; it does not create independent stereo synthesis. Continuous equal-power panning can be done downstream.

**Confirmed default:** YM `@mixmodel ym2612` uses the existing core's discrete-ladder stereo result for mixed outlets 1–2. The six channel stereo pairs remain clean stems. Consequently, summing those stems does not reconstruct the default mixed pair exactly.

Optional YM `@mixmodel digital` forms the mixed pair by summing those same host-rate clean stems. PSG mixed output likewise sums its four outputs. Use a fixed documented scale, shared between mix and stems, with no automatic normalization by active-voice count or clipping of the float mix. Reconstruction can overshoot; nominal full-scale calibration will be measured during renderer work. Analogue motherboard filters are a separate future feature.

All outlets must have the same reconstruction latency. No default extra diagnostic outlet; inspection and status can use attributes/console queries outside DSP, with an optional non-audio dump outlet considered later.

## 8. Timing, state and register ownership

### PAL / NTSC selection

**Confirmed requirement:** both objects support PAL and NTSC, at creation and through a runtime message:

```text
genmddj.ym2612~ @region pal
genmddj.sn76489~ @region pal

region pal
region ntsc
```

**Confirmed default: PAL for both objects.** Omitting `@region` selects PAL. Store region in presets and expose it as an inspectable attribute. Each instance selects its own region; changing one object does not alter another. A Max message can be fanned out to switch both together.

Use the existing handover's rational clock definitions:

| Region | Console master clock | YM input clock | PSG input clock |
|---|---:|---:|---:|
| NTSC | 53,693,175 Hz | Master / 7 | Master / 15 |
| PAL | 53,203,424 Hz | Master / 7 | Master / 15 |

Keep these as exact integer/rational definitions, not rounded chip-clock constants. YM native output occurs at master / 1008; PSG counter steps occur at master / 240. Region changes the emulated clock, not Max's sample rate, and does not add a 50/60-Hz tracker-update layer.

Proposed switching policy: apply the region change atomically at a DSP vector boundary, preserving chip registers, oscillator/envelope/counter state and reconstruction history. Preserve elapsed time and fractional clock progress while changing the subsequent clock rate; do not reset or retrigger voices. Repeated selection of the current region is a no-op. Timing continuity and latency must be tested during renderer implementation.

Preserve the meaning of the parameter's active input domain:

- A frequency entered as Hz or MIDI pitch is re-encoded for the new clock, retaining the requested pitch as closely as quantization permits. This includes channel-3 independent frequencies and constant connected frequency signals; region changes invalidate their encoder caches.
- An explicitly entered PSG divider or raw YM frequency pair retains its exact chip values, so its pitch changes with the clock. Track this ownership explicitly until a later semantic frequency input takes over.
- Original envelope rates, LFO rate codes, timer reload values and fixed noise-clock selectors retain their values; their physical timing changes with region.
- If optional physical-unit aliases such as timer milliseconds or LFO Hz are provided, re-encode those active targets for the new clock too. Do not guess their ownership from register contents.

Custom chip clocks remain an optional advanced extension. PAL/NTSC selection always restores the complete corresponding preset.

### Event processing

Signal inputs are read at host-sample timestamps; changed, quantized values become ordered register transactions. The chip continues on its own clock. Audio-rate modulation means frequent register changes, not replacing the chip with ideal continuous FM. Multiple writes before one YM native output can occur; the core retains its native sample-resolution behavior.

Ordinary Max messages become events at the next available vector boundary. An advanced sample-offset event form can support explicit timing. Do not claim ordinary UI messages are automatically sample accurate.

At the same host timestamp: queued message transactions execute in insertion order; connected signal values are then resolved together, with patch/mode and operator changes before frequency, then key events. Explicit note-trigger transactions install pitch/patch before key-on. Raw events retain order and never have their internal writes regrouped. Later implementation must freeze and test the complete cross-source ordering policy.

The audio thread alone owns mutable chip, semantic and latch state. Queue typed semantic transactions from Max message producers; use appropriate producer serialization rather than assuming Max has only one producer thread. Generate signal-driven changes directly inside the audio callback. No allocation, file access, locks or printing there. Whole transactions are admitted or rejected on bounded-queue overflow, with deferred error reporting; never enqueue half a frequency pair.

Maintain both semantic state and a register/latch decoder. Shared fields are packed from current state: changing attack must preserve rate scaling, changing AMS must preserve pan/FMS, and clearing a timer flag must preserve mode/run state. Action writes (key edges, noise reset, timer clears) cannot be discarded just because the byte equals a previous byte.

Raw interfaces, proposed as `write port address value` for YM and `write byte` for PSG, go through the same timeline and update semantic shadows when their meaning takes effect. A high-frequency latch write does not alone change the semantic frequency. Raw PSG bytes update latch selection even when no pitch has yet been fully assembled. Connected signal bindings can subsequently overwrite raw values for their targets; document that for trace playback, bindings should be disconnected. Do not rebuild an entire chip patch after each individual control update.

Maintain integer clock time with rational remainders across vectors. Writes at a native boundary precede its output, following the handover. Extract/reuse reconstruction separately from tracker scheduling. Start with the proven internal-44.1-kHz output path if it can be isolated without changing results; a direct-to-host higher-bandwidth renderer is a later, separately validated quality option.

Preset recall saves versioned semantic patch state, clock configuration, selected channel and inlet bindings, and replays it after reset. It is not an instantaneous save of oscillator/envelope phase. Raw opaque memory is not a persistence format. Define separate operations: chip reset, patch initialization, all-notes-off and immediate host-output mute. Chip reset retains native reset semantics. Object creation then installs the default musical patch while remaining silent (YM gates off, DAC disabled; PSG attenuators muted). A named initialization operation restores that musical default without confusing it with bare chip reset.

**Confirmed default-patch direction:** reuse the existing GENMDDJ piano preset. The selected default is `PIANO1`, the first factory piano, stored in `reference/genmddj/instrument-patches/01 piano1.gmi`. Its unchanged source copy and hash are recorded in SOURCE_SNAPSHOT.json. It is installed on all six YM channels with gates off, DAC disabled, and native stereo routing to both sides. The PSG starts with muted basic tones/noise; the piano request applies to YM.

The source record uses algorithm 2 and feedback 6. Preserve the preset's chip parameter values and convert its record-slot order 1,3,2,4 into logical operator order. The repository's `default_fm` label describes the related voice as a YM2612 grand-piano test patch from the Sega manual. Use the factory PIANO1 record as the exact data authority: do not substitute a similarly named DX7 electric-piano patch or assume every historical default_fm version is byte-identical. Tracker hold, macro-table and song fields are not part of the standalone chip patch. Recalling the named musical initialization patch restores these sound parameters; bare chip reset stays a separate operation.

## 9. Later implementation and verification gates

After discussion:

1. Freeze names, units, default inlet order, clock/pitch mapping, output scale and mix/stem policy.
2. Establish unchanged native-core tests from the pinned snapshot.
3. Implement semantic encoders and tests targeting shared-bit preservation, operator mapping, interleaved frequency latches, PSG latch transactions, mode changes and action writes.
4. Extract a standalone renderer with native-clock scheduling. Compare output against the original path without editing the active player worktree.
5. Add Max wrappers and help patches; compare renders at 44.1/48/96 kHz with different vector sizes. Verify all 14/5 outlets, summation, latency, signal/fallback ownership, DAC handoff and sustained modulation load.
   Include both regions and runtime switching: pitch-domain ownership, shared region messages, timer/noise timing, no implicit reset, and region recall in presets.
6. Verify bounds, malformed messages, queue overflow, reset during DSP and multiple-instance isolation; package for the user's platform.

No implementation in this planning pass. Reference files were copied and byte-checked; the recorded core hashes match the handover checkpoint. Audio, performance and Max host testing remain future work.

## 10. Decisions to discuss

1. Confirmed direction: `ch`-routed shared inlets, plus explicit channel messages. Proposed defaults are three YM inlets and two PSG inlets; optional fixed signal bindings support independent modulation.
2. Confirmed: original-YM ladder character is the default for the mixed stereo output, with clean channel stems and an optional digital mix mode.
3. Confirmed: preserve meaningful chip ranges, separate pitch from triggering, no implicit smoothing, silent startup with a playable YM piano patch, and bipolar audio/exact-byte DAC input.
4. Confirmed: Genesis PSG behavior for the SN76489 object.
5. Confirmed: PAL/NTSC selection on both objects, with PAL as the default and the domain-preserving runtime switching policy above.

6. Confirmed names: `genmddj.ym2612~` and `genmddj.sn76489~`. Both quantize requested Hz to the nearest representable frequency.
7. Piano direction confirmed: existing GENMDDJ preset; use factory PIANO1. Remaining proposed details: shared-signal retarget behavior and compact default inlet layout.

The best abstraction removes the bookkeeping without erasing the chip's musical behavior.
