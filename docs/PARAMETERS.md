# GENMDDJ chip objects — 0.1.8 controls

For the separate non-audio `genmddj.gmi` object, see [GMI reader messages, outlets and slider wiring](GMI_READER.md).

## Global Max attributes

The `channel` attribute selects the same channel as `ch N`; direct messages such as `ch 3 trigger` retain their existing behavior.

Global settings are native Max attributes, visible in the Inspector and usable with `attrui`, creation arguments, and ordinary attribute messages. They are saved with the Max patch.

| Object | Attributes |
|---|---|
| Both | `region`, `channel` (selected channel) |
| YM | `mixmodel`, `lfo.enable`, `lfo.rate`, `ch3.mode`, `timerA.value`, `timerB.value`, `timerA.run`, `timerB.run`, `timerA.flag`, `timerB.flag`, `dac.enable`, `dac.byte` |
| PSG | `noise.type`, `noise.clock` |

```text
genmddj.ym2612~ @region pal @lfo.enable 1 @lfo.rate 3
genmddj.sn76489~ @region pal @noise.type white @noise.clock tone3
```

Connect `attrui @attr region` or `attrui @attr lfo.rate` to the object's left inlet. Enum controls use menus; boolean controls use checkboxes. The editable `examples/global-attributes.maxpat` exposes every global attribute for both objects.

Messages such as `region ntsc` and `lfo.rate 5` set the same attributes. Queries such as `getregion`, `getlfo.rate`, and `getnoise.clock` print the configured value in the Max Console. Native attribute getters also support inspection from Max tools; no extra outlet is added. Numeric enum values keep their original codes: channel-3 mode 0–3, noise type 0–1, noise clock 0–3.

Attribute getters report the **configured scalar setting**, including accepted edits made while DSP is off. A connected signal takes priority in the audio engine without changing that stored setting. Playback applies queued edits at the next audio vector. Raw messages, aliases, initialization and preset recall also update the configured attribute state. Failed queue admission leaves the setting unchanged.

`writepreset` now saves configured sound settings, including edits made while DSP is off, instead of capturing a momentary modulation signal. Native Max attribute saving includes global timer run and DAC enable settings; reopening a patch restores those settings. Text sound presets still recall with gates off and timers stopped as described below.

One-shot actions (`trigger`, `reset`, `init`, `allnotesoff`, timer clears and noise reset) remain messages. Channel/operator sound controls remain channel-addressed messages or signal bindings. `@signals` is a creation-only inlet layout, not a mutable attribute.

## Routing and inlets

`ch N` selects a channel for unqualified messages and shared inputs. YM channels are 1–6; PSG channels are 1–4, with 4 the noise attenuator/gate. Frequency has no effect when PSG channel 4 is selected. Initial selection is 1.

| Form | Example | Effect |
|---|---|---|
| Selected parameter | `freq 440.` | Selected channel |
| Direct channel | `ch 2 freq 330.` | Channel 2; selection unchanged |
| Direct dotted name | `ch2.freq 330.` | Same direct address |
| Selected operator | `op 2 attack 24` | Operator 2 of selected YM channel |
| Nested channel operator | `ch 4 op 2 attack 24` | Channel 4, operator 2 |
| All channels | `ch 0 op 2 attack 24` | Operator 2 on every YM channel |
| Direct operator | `op 4 2 attack 24` | Channel 4, operator 2 |
| Dotted operator | `ch4.op2.attack 24` | Same direct address |
| PSG tone | `tone 2 freq 330.` | Tone 2, selection unchanged |
| PSG noise | `noise type white` | Shared noise generator |

Default YM inlets, left to right: **frequency Hz / messages**, **gate**, **DAC audio −1…1**. Default PSG inlets: **frequency Hz / messages**, **attenuation 0–15**. Ints and floats use those same units. `@ch N` sets initial selection.

`@signals name ...` replaces the default inlet list with 1–96 parameter bindings. Each inlet still accepts int/float input; the leftmost also accepts named messages. For example:

```text
genmddj.ym2612~ @signals ch1.freq ch2.freq ch1.gate dac.input
genmddj.sn76489~ @signals tone1.freq tone2.freq noise.attenuation
```

Unqualified bindings, such as `freq gate`, follow `ch`. Fixed bindings remain on their named channel. Overlapping bindings such as a channel gate plus one of its operator gates are rejected. Bindings are set at object creation, not during DSP. Numeric creation arguments use `@parameter value`, including dotted names.

Connected signals override scalar messages for that parameter. Messages update its fallback; disconnecting restores it. Retargeting a shared frequency or attenuation signal holds the old channel's last value. A shared gate returns the old channel to its stored gate, normally off. Send `gate 0` as the fallback before moving a held gate if the old channel must release. Gates are boolean: any positive value is high. Other discrete controls round to the nearest integer and clamp to their original range. Nonfinite signals are ignored and counted by `info`.

### Editing all voices together

Use `ch 0` followed by a complete channel or operator command:

```text
ch 0 algorithm 4
ch 0 op 1 tl 40
ch 0 op 4 release 8
ch 0 pan both
```

Each message updates all six YM channels. This is a one-message broadcast: it does not change the selected channel, input routing, or the meaning of later unqualified messages. Bare `ch 0` is rejected; `ch` / the `channel` attribute continue to select one real channel. Operator edits require a parameter and value; `ch 0 op 1` alone is incomplete. `ch N op O parameter value` also works for an individual channel.

Use these broadcasts to share an instrument patch across independently playing voices. Patch edits preserve each voice's pitch, gate and MIDI velocity offset. `midinote N pitch velocity` continues to address a single voice, N = 1–6. Broadcast `freq` or `note` deliberately sets the same pitch on all voices. `ch 0 trigger`, `ch 0 gate 0`, and `ch 0 keymask 15` control all YM voices, following the same manual gate/velocity rules as individual messages.

For the PSG, `ch 0 attenuation 5`, `ch 0 level 0.5`, and `ch 0 gate 0` include all four channels. `ch 0 freq 440`, `ch 0 note 69`, and `ch 0 period 200` address only the three tone generators. Noise clock/type remain global controls.

The complete broadcast is validated and admitted to the audio queue together: an invalid command or insufficient queue space applies no part of it. Connected signals retain priority over their individual scalar fallbacks. Global controls and channel-3-only operator frequencies are not broadcast; send their ordinary explicit messages. `@signals` continues to use individual or selected-channel bindings.

## YM channel controls

| Name | Values | Meaning |
|---|---|---|
| `freq` | Hz, nearest attainable base frequency | Packs complete FNUM/block; no gate change |
| `note` | Fractional MIDI note | Frequency alias; 69 = 440 Hz |
| `gate` | 0 / 1 | All four operator keys; 0 releases, rising 1 starts |
| `trigger` | Event | Explicit key-off/key-on; accepts `ch N trigger` |
| `keymask` | 0–15 | Bits 0–3 address logical operators 1–4 |
| `algorithm` | 0–7 | FM routing |
| `feedback` | 0–7 | Operator-1 feedback |
| `pan` | off/right/left/both or 0/1/2/3 | Chip hard left/right routing |
| `panleft`, `panright` | 0 / 1 | Separate pan bits |
| `ams` | 0–3 | LFO amplitude sensitivity |
| `fms` | 0–7 | LFO frequency sensitivity |

An unchanged high gate does not restart a decayed piano. Use `trigger` or a low-to-high gate edge. A connected gate signal still has priority: `trigger` retriggers a high signal-held gate, and respects a low signal gate. No implicit smoothing or voice allocation is applied.

## YM instrument bank

Each YM object has its own **256-slot bank, numbered 0–255**. On creation it loads the 32 ordinary GMI files shipped in `presets/ym2612/factory`, into slots 0–31; PIANO1 is slot 0. Slots 32–255 start empty. The bank is loaded from files, not compiled into the external. Only the existing silent-startup PIANO1 sound remains as a fallback if the folder is missing. Import/store changes only this object's memory; `init` and `reset` leave bank slots intact.

**Numbering changed in 0.1.5.** Saved 0.1.4 bank data migrates automatically: old slot 1 becomes 0, old 256 becomes 255, and the sound bytes remain intact. Existing numeric `preset`, `storepreset`, `importpreset` and `exportpreset` messages must have their slot argument reduced by one. Channel numbering is unchanged: 1–6, with 0 for all channels.

| Message | Action |
|---|---|
| `preset 2 6` | Recall slot 6 on channel 2 |
| `preset 0 6` | Recall slot 6 on all six channels |
| `importpreset 33 "bass.gmi"` | Load an FM `.gmi` file into slot 33; no voice changes yet |
| `storepreset 2 33` | Store channel 2's configured instrument in slot 33 |
| `exportpreset 33 "/full/path/bass.gmi"` | Export slot 33 as `.gmi` |
| `presetlist` | Print occupied slot numbers and names in the Max Console |
| `readbank "/full/path/to/folder"` | Replace the memory bank with that folder's GMI files |
| `readbank factory` | Load the package's factory GMI folder |
| `reloadbank` | Explicitly reread the most recently loaded folder |

Folder files load in **natural alphanumeric filename order**, ignoring case: `1 piano.gmi`, `2 brass.gmi`, `10 bass.gmi` become slots 0, 1 and 2. Filenames determine ordering, not explicit slot addresses. There is no manifest. Only visible `.gmi` files in that folder are loaded; subfolders and other files are ignored. At most 256 files are accepted. An empty folder, missing folder or any invalid GMI rejects the entire load and preserves the previous bank.

`readbank` replaces all occupied slots but leaves currently playing channel sounds alone; use `preset` to apply a loaded slot. Adding or renaming files may change slot numbers on the next load. Files are never watched or reread automatically. The embedded bank is authoritative when reopening a saved Max patch; its source folder path is remembered only for explicit `reloadbank`. A missing source folder cannot prevent embedded instruments from reopening. `@bankfolder "/full/path/to/folder"` selects a folder when creating a new object. Ship the whole Max package to retain the default factory folder.

Recall applies algorithm, feedback, AMS/FMS, and all four operators' sound settings, including the internal bank's SSG-EG flags. It preserves each channel’s current pan, selected-channel routing, pitch, gates, MIDI note identity, and velocity. Pan bits stored in the instrument are ignored on recall, including `preset 0 slot` broadcasts; left, right, both and off settings stay as configured. Each voice's velocity offset is applied to the new base TL and carrier mask. Recall never retriggers; a held note changes sound immediately. Chip-global region, LFO, timers, DAC settings, special-mode pitches, and output model are independent of the bank. Connected signals retain priority. Recalling an older AM-only GMI clears previous SSG flags.

Store captures configured base settings (including the channel’s current pan for file round trips and saved Max state), excluding MIDI velocity attenuation and momentary signal modulation. It retains the name and tracker metadata from the last recalled instrument on that channel. Ordinary channel edits do not modify a bank slot until `storepreset` is sent. `storepreset` requires a single source channel, 1–6; channel 0 is only for recall.

**Saving the Max patch embeds every occupied bank slot and the six edited channel instruments.** Reopening does not need the original imported files. It restores the instrument sounds with notes off, rather than saving active notes, velocity, phase, or envelope progress. Existing global attributes are saved separately. The hidden, versioned `bankdata` attribute is managed by the object; do not edit it manually. Whole-object `.gmpreset` files continue to capture sound settings and do not contain the instrument bank or tracker metadata.

Imports accept exactly the 72-byte `GMDJINS1` FM format and validate native sound ranges before replacing a slot. Names and tracker metadata—including hold/volume, macro references, transpose and pitch sweep—are preserved for export but do not execute tracker behaviour. Record slots OP1/OP3/OP2/OP4 are translated to the object's logical OP1/OP2/OP3/OP4 numbering. Factory names follow GENMDDJ's build rule: filename-derived uppercase names, at most eight characters. Imported names are retained.

In a GENMDDJ FM record, each operator's AM byte also stores SSG-EG. Bit 0 is AM, bits 1–3 must be zero, and bits 4–7 store the shape (0 for off, hex 8–F for enabled). In logical OP1–4 order these are file offsets 21, 41, 31 and 51 (decimal, zero-based, including the header). Import rejects reserved bits and shapes 1–7.

Max can keep hold, alternate or invert set while SSG is disabled. The tracker cannot retain these inactive flags. To avoid losing settings, `exportpreset` asks you to enable SSG or clear those flags on the indicated operator, then store the instrument again. Embedded Max banks keep all flags unchanged.

File exports overwrite the requested file. Use full paths for predictable export locations; import also searches Max's search path. Quote paths containing spaces. File successes and errors appear in the console; no additional outlet is added.

Bank commands received on Max's scheduler thread are deferred in order to the main thread. For a combined sequence of bank commands and ordinary sound edits, pass the whole sequence through `deferlow` before sending it to the object, so all operations retain order. File I/O, bank parsing and capture never run in the audio callback. Recall is admitted as one complete batch; rejected queue admission leaves both sound configuration and channel instrument metadata unchanged.

The bank is YM-only. GENMDDJ's FM factory instruments are not converted to PSG instruments. Open `examples/instrument-bank.maxpat` for bank controls, or `examples/midi-notes.maxpat` for polyphonic playing with shared preset selection. See [Factory instruments](FACTORY_INSTRUMENTS.md) for the numbered list.

## YM MIDI notes and velocity

`midinote N pitch velocity` addresses chip channel **1–6**, independently of `ch`. Pitch is MIDI **0–127**, including fractional pitches; 69 means 440 Hz. The requested pitch maps to the nearest achievable frequency for the current PAL/NTSC clock. Velocity is an integer **0–127**.

```text
midinote 1 60 127
midinote 1 60 64
midinote 1 60 0
```

A positive velocity sets pitch, adjusts carrier levels, and retriggers in one queued event. Velocity zero releases the channel only when its pitch matches that channel's current MIDI note. It does not retune the channel. An old note-off for a different pitch cannot stop a replacement note. Repeated notes of the same pitch cannot be distinguished by this three-number message; their note-offs release the current matching note.

TL is attenuation, so velocity adds attenuation to the patch's carrier TL values:

```text
extraTL = round(-20 * log10(velocity / 127) / 0.75)
effectiveTL = min(127, baseTL + extraTL)
```

| Velocity | Extra carrier TL |
|---|---|
| 127 | 0 |
| 64 | 8 |
| 32 | 16 |
| 1 | 56 |

This gives approximately proportional amplitude, quantized to native TL steps. It preserves the carriers' relative levels until a value reaches 127. Modulator TL remains unchanged.

| Algorithm | Carrier operators (logical numbering) |
|---|---|
| 0–3 | 4 |
| 4 | 2, 4 |
| 5–6 | 2, 3, 4 |
| 7 | 1, 2, 3, 4 |

Base TL stays separate from velocity: repeated notes do not accumulate attenuation, edits to `tl` change the base, and sound presets save the base. Changing `algorithm` remaps the velocity offset to its new carriers. The offset stays in place during note release. A manual `trigger` or positive scalar channel/operator gate returns that channel to its unscaled patch level and clears MIDI note tracking. Manual gate-off clears tracking but retains attenuation through release.

Connected frequency and gate signals retain priority. A connected TL signal supplies the base TL before the carrier offset. Direct raw TL or algorithm writes clear velocity attenuation for that channel so register values remain exact; unrelated raw writes preserve it. `init` and `reset` clear MIDI performance state. The helper affects FM operators only: it does not scale PCM when channel 6 is in DAC mode. It is not implemented for the PSG.

Open `examples/midi-notes.maxpat` for `notein → poly 6 1 → pack i i i → prepend midinote`. `poly` allocates the six chip voices; N is a chip voice number, not the input MIDI channel. No `mtof` is needed. The object itself does not allocate voices.

## YM operator controls

Use `op O name value`, `op C O name value`, or `chC.opO.name value`. C is 1–6, O is **logical** operator 1–4; register-slot order is hidden.

| Name | Native range | Function |
|---|---|---|
| `multiple` | 0–15 | Frequency ratio code; 0 means 0.5× |
| `detune` | 0–7 | Original encoded detune; key-code dependent |
| `tl` | 0–127 | Total attenuation, about 0.75 dB per step |
| `ratescale` | 0–3 | Key scaling of envelope rates |
| `attack`, `decay`, `sustainrate` | 0–31 each | Attack, first decay, second decay |
| `sustainlevel` | 0–15 | Sustain attenuation code |
| `release` | 0–15 | Release rate code |
| `amenable` | 0 / 1 | Enable amplitude modulation |
| `ssg.enable`, `ssg.invert`, `ssg.alternate`, `ssg.hold` | 0 / 1 each | Four independent SSG-EG flags |
| `gate` | 0 / 1 | One operator's key |

Aliases: `level` maps linear 0–1 to TL; zero chooses maximum attenuation, not guaranteed exact silence. `ratio` maps 0.5–15 to the multiplier codes. `detunesigned` maps −3…3 to the encoded detune. Original envelope codes retain their chip-specific zero-rate and final sustain-level behavior; they are not milliseconds.

Changing one field preserves neighboring fields in the register. Frequency high/low pairs always write together, including their shared latch. Algorithm and operator parameters are independent for all six channels.

## YM global controls

| Name | Values / units |
|---|---|
| `lfo.enable`, `lfo.rate` | Boolean enable; native rate 0–7 |
| `ch3.mode` | normal / special / csm (0 / 1 / 2); numeric 3 is the raw combined mode |
| `ch3.op1.freq` … `ch3.op4.freq` | Independent Hz targets in special/CSM mode |
| `timerA.value`, `timerB.value` | 0–1023 / 0–255 reload values |
| `timerA.period`, `timerB.period` | Milliseconds converted once to nearest reload code at the current region |
| `timerA.run`, `timerB.run` | Boolean run bits |
| `timerA.flag`, `timerB.flag` | Boolean status-enable bits |
| `timerA.clear`, `timerB.clear` | One-shot status-clear events |
| `dac.enable` | 0 / 1; DAC replaces channel 6 |
| `dac.input` | Bipolar −1…1 converted to 8-bit data; zero = 128 |
| `dac.byte` | Exact 0–255 DAC data |
| `mixmodel` | ym2612 (default ladder mix) / digital (clean stem sum) |

Channel 3 special mode inherits the normal channel pitch for operators without explicit overrides. Operators may be programmed before entering the mode. `ch 3 freq` in special mode broadcasts to all four operators; subsequent operator changes are independent. Returning to normal reapplies the ordinary channel frequency. `ch 3` followed by `op 2 freq 330` also works. Operator-frequency bindings on other selected channels have no effect.

CSM requires Timer A to run. Native mode 3 is distinct from CSM, matching the core. Timer events occur at native chip step resolution. Timer-period aliases are conveniences for calculating reload values: a later region change keeps that reload code, so its duration changes. A connected period signal continually calculates its target duration.

DAC uses channel 6's existing pair of outlets; the six FM patches remain stored. Switching DAC does not trigger FM. The leftmost mix retains ladder character with DAC enabled.

## PSG attack–hold–release envelopes

Each of the **three tone channels and the noise channel** has an optional AHR envelope, **disabled by default**. This is a wrapper feature that writes the chip's native integer attenuation register; it adds no floating-point output gain.

| Parameter | Range | Default |
|---|---|---|
| `env.enable` | 0 / 1 | 0 (bypass) |
| `env.attack` | 0–60000 ms; fractions allowed | 0 ms |
| `env.hold` | 0–60000 ms; fractions allowed | 100 ms |
| `env.release` | 0–60000 ms; fractions allowed | 250 ms |

Use `ch N env.attack 20`, `tone N env.attack 20`, `noise env.attack 20`, or the dotted forms `tone1.env.attack` / `noise.env.attack`. Unqualified `env.attack 20` follows the selected channel. `ch 0 env.enable 1` and the other `ch 0 env.*` messages address all four envelopes. Envelope parameters also accept fixed `@signals` bindings.

```text
ch 1 attenuation 4
ch 1 env.enable 1
ch 1 env.attack 20
ch 1 env.hold 100
ch 1 env.release 250
ch 1 trigger
```

Enabling an envelope makes that channel idle and silent until triggered; it does not start a note. The channel's configured attenuation/level is the **peak**. Attack rises from zero to that peak, hold stays there, then release falls to zero automatically—even if the gate remains high. `trigger` always restarts attack from zero, without resetting the tone oscillator or noise generator. A rising `gate` also starts the envelope. An unchanged high gate does not retrigger. `gate 0` starts release early from the current level; repeated gate-off does not restart an ongoing release. A connected gate signal has priority, including preventing a trigger when low.

Attack/release are linear in amplitude before quantization. For a positive envelope level, the extra attenuation is `round(-20 * log10(level) / 2)`, added to the configured attenuation and clamped to 15. Envelope zero writes native mute 15. Consequently the familiar 2 dB steps remain audible, and the fade may reach mute before its nominal release time. Base attenuation remains separate: editing `attenuation` changes the peak, and presets never capture envelope attenuation as a new base.

Times are in milliseconds, independent of PAL/NTSC and host sample rate. Each stage reads its duration when it begins; edits to an already running stage apply on the next occurrence. Zero-length stages are skipped. The same settings produce identical audio across different vector sizes at the same host sample rate.

Disabling the envelope immediately returns to ordinary PSG gate/attenuation control. With envelopes disabled, `trigger` simply opens that channel's gate. `ch 0 trigger` triggers all four channels. `allnotesoff` starts enabled envelopes' release, subject to connected gate priority; disabled channels mute immediately. `init` / `reset` clear all envelope activity and restore the disabled defaults.

A raw volume-register write disables the envelope on that channel and keeps the requested volume exact. Unrelated raw pitch/noise writes preserve envelope settings and base attenuation. A connected envelope-enable signal can subsequently override that raw disable.

Envelope enable and time settings are saved in Max patches through a hidden `envelopedata` attribute and in `.gmpreset` sound snapshots. Running envelope position is not saved; reopened patches start idle. See `examples/psg-envelopes.maxpat` for four independent controls and shared trigger/bypass messages.

## Genesis PSG controls

| Name | Range | Function |
|---|---|---|
| `toneN.freq` | Hz | Complete nearest 10-bit divider |
| `toneN.note` | Fractional MIDI note | Frequency alias |
| `toneN.period` | 0–1023 | Exact divider; zero behaves as one in this core |
| `toneN.attenuation`, `noise.attenuation` | 0–15 | 0 loudest, 15 mute |
| `toneN.level`, `noise.level` | 0–1 | Quantized 2 dB attenuation alias; 0 mutes |
| `toneN.gate`, `noise.gate` | 0 / 1 | Mute / restore attenuation, or trigger / release when AHR enabled |
| `noise.type` | periodic / white or 0 / 1 | Noise feedback mode |
| `noise.clock` | fixed0 / fixed1 / fixed2 / tone3 or 0–3 | Shift-clock source |
| `noise.reset` | Event | Rewrites current noise control and restarts LFSR |

N is 1–3. Changing noise type or clock resets the noise LFSR. An unchanged signal value does not repeatedly reset it. Muting tone 3 still allows it to clock noise. There is no arbitrary independent noise frequency, native envelope, duty-cycle or phase-reset control. The core uses the Genesis PSG behavior; this object does not select Master System or TI variants.

## Region and pitch

Both default to PAL; `@region pal/ntsc` configures creation, and `region pal/ntsc` changes a running instance. Console master clocks are 53,203,424 Hz PAL and 53,693,175 Hz NTSC; YM input clock is master/7, PSG input clock master/15.

Hz requests minimize absolute frequency error. YM searches all eight blocks using the core's integer phase increment, with deterministic musical-octave tie preference. The requested frequency is the unmodulated multiple-1/detune-0 base, not an arbitrary FM patch's strongest harmonic. PSG compares adjacent legal dividers. Below-range requests clamp to the lowest tone; PSG zero frequency does not mute. YM zero stops base phase advance and does not key off.

On a region change, Hz/note targets are re-encoded to preserve pitch as closely as possible. Exact PSG periods and raw YM frequency codes retain their values and change pitch with the clock. Envelope, LFO, noise and timer codes keep their native values. Chip phase/counter state and reconstruction history continue; no reset or rekey is implicit.

## Audio outlets and timing

| Object | Outlets, from left |
|---|---|
| YM | 1–2 mix L/R; 3–4 ch1 L/R; 5–6 ch2; 7–8 ch3; 9–10 ch4; 11–12 ch5; 13–14 ch6/DAC |
| PSG | 1 mono mix; 2 tone1; 3 tone2; 4 tone3; 5 noise |

YM channel pairs are clean mono voice copies controlled by chip pan bits. The default mixed pair includes the native ladder response, so summing clean stems does not reproduce it. `mixmodel digital` sums the clean stems exactly. PSG mix is the sum of its four stems.

All outputs share reconstruction timing. Native integer output is scaled by 1/32768, reconstructed through the existing 15-tap/256-phase internal 44.1 kHz path, DC-filtered, then delivered causally at the host rate. A PSG voice is approximately full-scale at attenuation 0; summed voices and filter overshoot can exceed ±1. There is no automatic normalization or clipping. Start with modest downstream gain.

Supported host rates are integer 8,000–192,000 Hz. The internal bandwidth stays based on 44.1 kHz even at higher host rates. Message batches apply at the next audio vector boundary; while DSP is off they wait for processing. Signal changes apply per host sample, before the next native output. Signals are processed in inlet order with all gate bindings last. Native chip sample timing remains the resolution limit. There is no sample-offset message API.

## State, files and diagnostics

| Message | Effect |
|---|---|
| `init` | Restore silent startup: YM PIANO1 or muted PSG; retain region/mix choice |
| `reset` | Bare core reset, no piano; retain region/mix choice |
| `allnotesoff` | Store gate-off on all channels |
| `info` | Console pitches, region, selection, invalid-signal and queue counters |
| `writepreset /full/path/piano.gmpreset` | Save versioned text sound preset |
| `readpreset /full/path/piano.gmpreset` | Validate then queue the whole preset |
| `write port address byte` (YM) | Raw 0/1 port and decimal 0–255 address/data |
| `write byte` (PSG) | Raw decimal 0–255 bus byte |

Quote file paths containing spaces. Presets retain configured sound values, region, mix and selected channel. They restore with gates off and timers stopped; they do not save oscillator phase or active notes. Signal bindings live in the saved Max object text, outside the preset file. Connected signals continue to override recalled values. Use `init` to restore PIANO1. For channel-addressed `.gmi` instruments and bank persistence, use the instrument-bank commands above.

`allnotesoff` releases ordinary gates; connected high gates retain ownership and CSM can keep generating timer-driven notes. Lower those signals and stop Timer A to stop those sources. Use downstream gain for an immediate universal audio mute.

Raw writes update decoded semantic state and preserve bus order. Use disconnected parameter signals for raw trace playback, since a signal can immediately overwrite the corresponding raw setting. Raw writes and semantic controls are advanced alternative ways to address the same chip state.

The audio callback does no allocation, file access, printing or mutex acquisition. Producers serialize admission into a bounded 4,096-event queue; an oversized/full batch is rejected in its entirety. `info` and preset saving read published snapshots outside the audio thread.
