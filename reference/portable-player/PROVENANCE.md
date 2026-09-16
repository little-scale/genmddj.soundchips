# Portable Player Provenance Ledger

This file records implementation inputs, comparison oracles and incorporated dependencies for the
portable GENMDDJ player. Add an entry before incorporating external code or source-derived tables.

## Repository-owned implementation inputs

| Input | Use |
|---|---|
| `src/main.asm` | Authoritative GENMDDJ format, sequencing and register-emission behaviour |
| `src/z80/driver.asm` | Authoritative ordering/cadence of GENMDDJ sound-chip and DAC writes |
| `user-tools/genmddj-instrument-patcher.html` | Existing repository-owned YM2612 audition prototype and test ideas |
| `user-tools/player/genmddj-player.c` | ROM-backed reference-render workflow and `.gmdj` container validation |
| `user-tools/genmddj-savetool.html` | Saved-data layout cross-check |
| `samples/` and `tools/makesamples.py` | Repository-owned KIT source audio and authoritative conditioning/gain-pool behaviour |

These files are part of the GENMDDJ repository and covered by its repository licence.

## Comparison oracles

| Oracle | Mode | Incorporated code? | Notes |
|---|---|---:|---|
| [Genesis Plus GX at `27426f0`](https://github.com/ekeeke/Genesis-Plus-GX/tree/27426f00aa68f9f358c86919e8a40985326fa05b), MAME YM2612 option | Black-box song audio plus separately compiled native register traces | No | Restrictive non-commercial redistribution terms; source is supplied explicitly by the developer and compiled only by an opt-in conformance tool; never linked into the player |
| [Genesis Plus GX at `27426f0`](https://github.com/ekeeke/Genesis-Plus-GX/tree/27426f00aa68f9f358c86919e8a40985326fa05b), integrated PSG | Separately compiled native generator-state traces | No | Same development-only boundary: a source path is supplied explicitly to the opt-in conformance tool; no source or binary is linked into or distributed with the player |
| [Genesis Plus GX at `27426f0`](https://github.com/ekeeke/Genesis-Plus-GX/tree/27426f00aa68f9f358c86919e8a40985326fa05b), Nuked YM2612 option | Black-box high-accuracy song audio comparison | No | Existing local oracle only; not linked into the portable player |
| [Nuked OPN2 at `335747d`](https://github.com/nukeykt/Nuked-OPN2/tree/335747d78cb0abbc3b55b004e62dad9763140115) | Behavioural cross-check of operator/LFO/EG ordering and generated-table verification | No | LGPL-2.1-or-later; no source, tables or binary incorporated |
| GENMDDJ ROM at the target baseline | Black-box sequencer/register/audio behaviour | No | Used only by development/conformance tests |

The final portable player must not require these oracles at runtime.

The native trace harness currently produces bit-identical output against the pinned MAME-derived core
for all 797 controlled profile/value traces: all eight algorithms, feedback 0–7, every detune setting
at all 32 key codes, every multiplier and total level, every operator key mask and stereo pan state,
every block plus F-number
bit-boundary cases, every attack/first-decay/second-decay/release rate and sustain level, FMS 0–7,
all four rate-scale settings at every key code through attack/decay/sustain/release, AMS 0–3, all
eight enabled LFO rates, all enabled SSG-EG shapes during fast cycling, slow attack and
key-off, channel-3 special mode both alone and with every FMS depth, CSM/Timer A, composite Timer A/B
status control, changing DAC streams, and four deterministic mid-note register-mutation schedules
plus eight reproducible all-channel stress seeds. Song-level and output-reconstruction measurements
are recorded separately in `FIDELITY.md`; exact native samples do not by themselves prove sequencer
or analogue-output fidelity.

The PSG trace harness likewise produces exact generator state for all 1,066 controlled profiles: 47
long 65,536-tick traces cover five representative tone dividers including zero, all eight noise
controls, every tone/noise attenuation code, the power-on data latch and a dynamic
attenuation/period/noise-mode schedule; 1,019 additional 2,048-tick traces cover every remaining
ten-bit tone divider. This proves the digital counter/LFSR boundary against
the pinned integrated-PSG oracle, not a particular console motherboard's downstream analogue path.

## External documents and incorporated dependencies

| Document | Author/publisher | Use | Incorporated material |
|---|---|---|---|
| *SN76489AN Digital Complex Sound Generator* data specification | Texas Instruments Semiconductor Group | Tone-counter divide relationship, 2 dB attenuator weights, noise-rate selection and native write/latch protocol | Behavioural specification only; no source code |
| *Genesis Software Manual* sound supplements | Sega Enterprises Ltd. | Genesis-facing YM2612/PSG register descriptions and software-visible behaviour | Behavioural specification only; no source code |
| *YM2608 Application Manual* (English translation) | Yamaha Corporation; community translation | Key-code equation, detune table, envelope, timer and LFO behavioural cross-checks shared with the YM2612 family | Behavioural specification and independently generated numeric tables; no source code |
| *YM3438 Application Manual* | Yamaha Corporation | Register layout and FM algorithm cross-checks for the closely related six-channel OPN2-compatible part | Behavioural specification only; no source code |
| Emscripten 6.0.6 | Emscripten authors; MIT and University of Illinois/NCSA licences | Compiles the repository-owned C core and thin ABI to WebAssembly/ES module output | Build-tool runtime glue only; no emulator implementation or chip tables |

The copies consulted are publicly archived scans. They are references, not redistributed build inputs.
Genesis-specific digital PSG behaviours not settled by these manuals (precise LFSR taps, initial
phase and period-zero handling) are now guarded against the local pinned oracle; downstream console
analogue filtering still requires measurement-backed hardware recordings. The YM2612 core's
discrete ladder itself is separately differential-tested and is the named default output profile.

The pinned Genesis Plus GX sources were consulted to identify observable behaviour and oracle
configuration: native FM cadence, operator MEM ordering, 12-bit EG counter wrap, SSG-EG transition
semantics, channel-3 special-frequency routing, post-sample CSM/Timer A ordering, carrier and streamed
DAC quantisation, discrete ladder offsets, PSG LFSR/timestamp behaviour, and the fact that the
libretro build enables high-quality band-limited FM/PSG resampling while its optional Model-1 low-pass
is off.
The pinned Nuked source was consulted for operator modulation shifts, feedback scaling, bitwise FMS,
AMS shifts and output-before-state-advance ordering. The generated logarithmic sine/exponential tables
were compared entry-by-entry but were independently generated from their documented equations. The
positive-quarter LFO phase-modulation table is likewise generated locally from the documented
per-F-number-bit shift and truncation equations; no emulator coefficient table is incorporated.

For the ROM write checkpoint, a temporary local build of the same pinned Genesis Plus GX revision was
instrumented at its existing YM2612 and PSG write boundaries. It reconstructed YM address/data pairs
and logged the emulator's Z80/PSG master-cycle timestamps to CSV. Later development-only markers also
recorded 68K BUSREQ/Z80-RAM publication boundaries and selected GENMDDJ VBlank-handler program
counters; those traces partition scheduler, grid-redraw and pending-interrupt costs. Engine exit,
row-advance, table-HOP and WAVE-rebake markers further separate complete handler spans from the
assertion phase of an individual mailbox copy. The twelve-second table-transport capture used for
that classification was reproduced byte-for-byte before its active-stream timings replaced the
older regression constants. A temporary
per-channel output probe and FM/PSG-isolated renders additionally measured the chip phase carried
through the deterministic v0.20 boot/player handshake. A temporary one-time key-on probe additionally
recorded the global YM envelope counter and subcycle at the first musical note, establishing the
silent modulo-12,285 envelope epoch needed after reset. An isolated finite-gate PC/write capture
also established the light-workload post-overrun VBlank phase and the residual `push_scb` to rotating
Z80-poll visibility interval: relative first key-on/key-off cycles were 559,842/7,994,037 NTSC and
559,543/9,013,048 PAL. Separate forced-NTSC and forced-PAL captures
establish the two region-specific startup offsets; the reference frontend checks the core's reported
region before accepting a PAL render. Current scheduler captures install the temporary SRAM image and
then reset the core, matching the shipping player's initialization order and ensuring that each trace
starts from the same chip, timer and Z80-driver state. Earlier captures made before that reset-order
correction are not used as regression constants. These observations were reduced to clock
counts and black-box comparison metrics without copying emulator source or coefficient data into the
player. The auxiliary `68K-*` and `WAVE-INC` rows identify program/publication phases and are excluded
from chip-stream identity comparisons. The patch and resulting binary are development-only
external-oracle material: neither is copied, linked, built or distributed by this repository.
Repository tests cover the portable observer and comparator with synthetic traces; live ROM capture
still requires a separately supplied ROM and compatible external core.

The current structural-command checkpoint used the branch-local v0.20 source baseline
`46de20d9f383144bdecae2fd7f5217b0eac41919` (`release: prepare V0.20`). The exact headered ROM fed to
the reference player had SHA-256
`9a85eb5ceaafa7fbce06f75051496e2580b74f20985d44480d30d160f2034934`; its assembled raw image had
SHA-256 `026131e5f94064e8a8496b53cce78187d4f031e86866e761efaff6ab93a307dd`. Earlier partial structural
claims captured a different checkout's ROM and are superseded by this revision-pinned complete
796-event YM / 202-byte PSG result. `run_oracle.py` now prints every executable/core/ROM digest, and
the fidelity-matrix report embeds the same provenance so later comparisons cannot silently mix ROM
revisions.

The PSG compose-lifetime checkpoint uses that same ROM, reference frontend and instrumented core.
The repository demo contributes a complete 1,271-byte post-boot PSG stream. Two generated fixtures
then isolate 622 pitched-noise bytes after AHD silence and 1,219 TONE/empty-lane bytes with simultaneous
SWP, VIB and TRM. Two table/SWP fixtures contribute 1,206 ordinary-range and 1,258 boundary-crossing
TONE bytes, including the ROM's retained-period behavior for invalid effective notes; the equivalent
NOISE fixture contributes 1,556 bytes across control and pitched-rate publication. A modulated PSG
echo fixture adds its complete 2,452-byte target-compose stream, and a PSG retrigger/modulation
fixture adds 1,427 bytes proving period/LFO continuity across AHD restarts. A pitch-swept FM echo
adds 2,292 musical writes covering trigger reload, decay and finite-gate expiry; a pitch-swept FM
`R` fixture adds 236 more, distinguishing full-depth trigger publication from the next tick's decay.
A two-sided FM table-range fixture adds 1,272 musical writes proving endpoint clamping, in deliberate
contrast to the retained-period PSG boundary captures. Stacked-pitch and cold-first-note `L` fixtures
add 1,272 and 252 writes proving logical-note/block glide arming independently from the physical pitch
shadow. Matching TONE fixtures add 1,272 and 203 PSG bytes proving the corresponding logical-period
source, reset-zero edge and first-tick decay order. Only the resulting write tuples, master-cycle
spans and hashes are kept in the portable tests. An isolated PERC sweep fixture adds 476 musical
writes proving the ROM's sweep-driven repetition of an otherwise unchanged channel-3 block; its
`R`-retrigger companion adds 770 writes proving full-depth reload on every restrike, and a phrase-`L`
companion adds 1,458 writes proving the same repetition while the ignored glide offset decays. A
deliberately out-of-role instrument fixture adds
62 YM events and 145 PSG bytes proving that the ROM routes by fixed hardware `c_type`; it contains
repository-generated union records, not extracted instrument data. The external core and ROM remain
development inputs.

The FM-table-to-DAC checkpoint uses the same revision-pinned v0.20 ROM and instrumented core with a
repository-generated `table-dac-overrides` song. The captured reference contributes 203 common
post-prewarm YM musical writes, a 250-byte WAVE-bank-3 window, the established 778-byte rate-2 KIT
payload and four ownership-transition timestamps over 64,480,785 master cycles. Only those write
tuples, hashes and timing measurements are retained. This evidence establishes that B/S commands
accepted while ordinary FM owns F6 persist into later WAVE/KIT/WAVE instruments on that channel; no
ROM, emulator source, instrument data or sample data was copied into the player.

The WAVE-plus-PSG-GROUP checkpoint uses that same ROM/core pair and a repository-generated fixture
which visits every GROUP mode while a modulated WAVE owns FM6's rotating DAC job. The retained
evidence is the complete 149-byte post-boot PSG stream and duration, the complete seven-event
post-prewarm musical YM stream, and thirteen sampled DAC-arm timestamps spanning the first GROUP
cycle. A pitched-white-NOISE companion retains its complete 929-byte post-boot PSG stream and the
same timing classes, guarding NO's later, intentional T3 divider/mute override. Together they cover
both sides of the order-sensitive T3 publication path. No external audio, program data or source was
incorporated.

The WAVE-table/transport checkpoint uses a repository-generated phrase-A/G/T fixture with three
mutable grooves. From the same local v0.20 ROM/core pair it retains the complete 1,048-event
post-prewarm musical YM stream, complete 35-byte post-boot PSG stream, their durations and 22 sampled
WAVE-arm timestamps. The instrumented BUSREQ stream additionally establishes that an ordinary/HOP
table frame's 32-byte WAVE request asserts 98,280 master clocks after its paired one-register SCB
request and spans 8,512 clocks. Its 22 row-advance SCBs separately establish cold, PSG-trigger,
resident/fresh-F1, table-HOP, nonzero-T and same-row WAVE-trigger assertion costs. The later WAVE
requests establish the SCB-length plus data-dependent LFO/bake relationship. A follow-up status/PC
capture establishes the five-native-sample Timer-A reload, sticky status, status-read/reset-write
ordering and instruction-boundary grants through the first row. These observations were translated
into independent scheduler state; no emulator timer or CPU implementation is linked or copied.
Inspection of the
repository's own v0.20 assembly identified T's retained integer-duration register as the cause of
its cross-phrase note lookup. No external program or audio data was incorporated.

The fully shaped one-track F1 checkpoint uses fresh regional verbose Timer-A/PC/BUSREQ traces from
the same local v0.20 ROM/core pair. Both first post-arm status reads occur 4,425 master clocks after
the arm at counter three and the matching reset writes occur at 4,905 clocks; the next native YM
sample occurs at 4,968 clocks on NTSC and 5,196 on PAL. Combining those observations with the
previously captured data-dependent 68000 publication and Z80 instruction boundary reduces an
independent 3,600-byte NTSC post-centre DAC window from 38 differing values to four; a separate
3,951-byte capture improves from 49 to eleven. The PAL capture retains 10,000 DAC values and 1,476 arm
times. Instruction-tail and Timer-A resume states selected by pass kind, grant offset,
request-to-grant slack, mailbox rotation and sampled counter make all retained DAC values byte-exact
and carry the capture across a one-row SONG loop and the following LIVE/CONT bar service. The later
prefix additionally uses request-relative `$00E3` clear timing, a captured `$0144` pending-DAC
continuation and native-sample phase guards; no rebake ordinal is used to select them. Maximum,
RMS and mean-absolute arm errors fall from 65,914/12,397/6,046 to 461/117/84 master clocks. No arm in
the complete 30-second capture exceeds the 500-clock bound; longer sustained behavior still requires
a fresh independent capture and is not represented as completed fidelity. The retained regression
evidence is limited to relative arm times, candidate hashes, counts and aggregate comparison
measurements. The external traces, ROM, emulator binary and audio remain local and are neither linked
nor copied into the portable player.

The one-track modulated-F6 timer checkpoint uses fresh fully shaped and lighter companion traces from
the same local v0.20 ROM/core pair. The 12,180-cycle workload establishes counter three at the first
DAC-loop read and the 5,388-master-clock post-arm native-sample phase; an independent 3,931-byte DAC
window first measured a reduction from 328 differing values to 75. A subsequent physical BUSREQ
capture supplies fourteen six-byte PSG-only SCB assertions: ordinary event-to-request delays span
153,355–153,594 clocks and groove-advance delays span 183,443–183,622. It also measures the first
sustained WAVE request 68 clocks ahead of the earlier estimate. Translating those request phases into
the independent scheduler reduces the same DAC comparison to 36 differing values and places every
captured SCB assertion within 218 clocks. The lighter workload instead establishes counter five and
4,692 clocks and retains 10,000 candidate DAC bytes plus sixteen oracle arm times in both regions.
Static and ownership-handoff classes were not inferred from either fixture; the independently
captured static handoff below remains a separate guard. No emulator timer code, tables or audio were
incorporated.

The plain F6 post-KIT checkpoint uses a separate fresh 1.5-second NTSC capture of the repository's
controlled `dac-handoff` song. Physical BUSREQ rows establish 128,716- and 364,784-clock initial
WAVE assertion delays plus the 105,264-clock sustained phase; status rows establish Timer-A counter
four and the next native sample 4,467 clocks after the restart arm. The repository's own Z80 source
establishes that mailbox copy precedes `wave_arm` and must not set `D_PLAY` or advance WAVE phase.
These observations were translated into portable scheduler state and independently pinned by the
53-byte common DAC prefix and control-write timing. The trace, ROM, external emulator executable and
audio remain local comparison oracles and are not distributed, linked or copied into the player. A
separate cold request row places the first post-arm rebake at 238,057 clocks and is now independently
regression guarded. The longer capture supplies the matching initial 8,106-clock SCB copy, sustained
ordinary/row-advance WAVE request phases, cold and settled VBlank work, 68K interrupt-boundary
variation and the counter-three/4,908-clock Timer-A phase. These observations are enabled only as one
guarded static NTSC F6 lifecycle. The trace also shows a Z80 Timer-A clear crossing the emulator's
audio-frame flush; the independently implemented scheduler applies the resulting extra counter step
only to a feed pass with the same boundary relationship. The first 13 control arms are within 73
clocks. The same capture supplies the first ordinary-FM ownership request's 39,368-clock engine
delay and 42,124-clock request-to-DAC-disable path; applying them as one guarded boundary moves that
write from 42,997 clocks early to 69 clocks late. The full 54-control maximum/RMS is therefore
67,648/23,266 clocks. R, table/bank and later ownership changes remain excluded. No emulator
implementation source lines or tables were copied.

The three-track F1/F2/F6 patch-budget checkpoint uses the same repository-generated
`dac-patch-budget` song and fresh reset-after-SRAM ROM/core pair. Its complete BUSREQ-history capture
contains every SCB, WAVE and DAC-stop request through the available phrase loops, including assertion
cycles, instruction-boundary grants, release spans, copied mailbox sizes, engine-entry delays and row
advance markers. The retained measurements establish five SCB payload classes, their 4,452–42,392
clock request spans, the 8,512-clock WAVE copy, the cold 208,811-clock DAC arm, native Timer-A phase,
immediate redraw re-entry and the settled 231,650-clock NTSC raster phase. These measurements are
enabled only while the exact static F1/F2/F6 topology remains valid. The ROM, trace and instrumented
emulator remain local comparison inputs; no emulator implementation source or tables were copied.

The dense `wave-mixed` checkpoint uses a separate repository-generated song with five ordinary FM
voices, a shaped/modulated WAVE on F6, three PSG tones and PSG noise. A complete instrumented capture
retains only timing measurements for 139 WAVE requests and the four observed SCB payload classes,
including their assertion cycles, physical copy spans, engine-entry relationship, cold arm,
row/loop workload and settled 231,650-clock NTSC raster phase. A follow-up timer-status and native-
update capture establishes counter four at the first post-arm read and places the first native sample
after its reset write 5,415 master clocks from the cold arm. Public regression data additionally keeps
the 139 relative DAC-arm timestamps, hashes of the cold musical and PSG write prefixes, and
hashes/counts for the first twenty-four readable interval checkpoints plus an aggregate, length-framed
hash covering all 108 byte-exact complete DAC intervals in the independent 109-arm capture (19,028
bytes). The trace also
places the first post-cold WAVE request 56 clocks across the Timer-A reset
instruction boundary used by the portable scheduler. A later captured WAVE request suspends a feed
before its already-planned Timer-A clear; after bus release the ROM executes that clear before its
next feed, so the portable scheduler now preserves the same pending action instead of synthesizing
an extra catch-up feed. The third early rebake crosses the following feed boundary: retained evidence
records its BUSREQ/grant/release timestamps and the 60-clock shorter post-release instruction tail
needed to emit the newly visible buffer byte. Later retained observations locate a 762-clock request
rephase, reversible one-sample Timer-A boundary corrections, and a request granted at Z80 PC
`$00DB`; the latter preserves the preceding feed, advances the dispatcher rotation and resumes after
its measured 3,435-clock tail. Further captures distinguish feeds interrupted at PCs `$0142`/`$0141`,
a shorter PC `$012F` dispatcher tail, a clear that completes just after BUSREQ, a Timer-A adjustment
which belongs only to the newly armed interval, and a later PC `$0148` request that crosses from an
idle poll into a feed. The ROM, external emulator, trace
and diagnostic output
remain local comparison inputs; no external source, table, program bytes or audio was incorporated
into the player.

The related phrase-register checkpoint retains a complete 791-event post-prewarm musical YM stream,
38-byte post-boot PSG stream and sampled WAVE-arm timing from a repository-generated E/O/M/V fixture.
The repository assembly establishes which handlers leave `d0` altered: E and FM O redirect, while M
and V are controls which preserve the real phrase row. No external program or audio data was used.

No source lines or coefficient tables from either emulator are present in the portable player. The
YM synthesis tables are generated by `tools/make_ym2612_tables.py` from documented equations, and the
Q15 resampler table is generated by `tools/make_resampler_table.py` from a repository-owned Kaiser FIR
and held-DAC response. The optional native-diff scripts accept external source paths and create
temporary compatibility headers; their output is test data, not a distributed dependency.

Emscripten is a build dependency only. Generated `web/dist/` artifacts are ignored in source control;
release packaging must reproduce the build, record the compiler version and carry any notices required
for distributed Emscripten runtime glue.

`tools/make_kit_bank.py` is a repository-owned, standard-library reimplementation of the existing
sample build formula. Its output was byte-compared against the full-volume prefix produced by
`tools/makesamples.py`; all 282,440 bytes agree. The portable asset stores only that prefix and
derives quieter pools at trigger time, so no external audio or emulator data is incorporated.

Each future entry must include title/project, author, stable URL or version, licence, exact material used
and whether redistribution is required.
