# Portable Player Fidelity Status

This is the living verification record for the ROM-independent player. It separates three questions
which otherwise become easy to conflate:

1. Does the C chip core produce the correct native-rate sample stream for a register trace?
2. Does the output reconstruction preserve that stream without aliasing or sample-rate-dependent tone?
3. Does the portable sequencer emit the same musical events and timing as the GENMDDJ ROM?

No single correlation score answers all three.

## Native SN76489 differential status

`tools/run_psg_native_diff.py` builds the portable core and a separately supplied, pinned Genesis
Plus GX integrated-PSG source as two development executables. It compares normalised generator state
at the chip's input-clock/16 counter boundary; the external source is never part of the player build.

All 1,066 controlled profile/value traces are exact. The 47 long 65,536-tick traces cover tone
periods 0, 1, 2, 15 and 1023; all eight periodic/white fixed/pitched noise controls; all 16 tone and
all 16 noise attenuation codes; the integrated chip's power-on data latch; and a dynamic schedule
combining attenuation, tone-period, fixed-noise and tone-3-clocked-noise writes. A further 1,019
2,048-tick traces cover every remaining ten-bit tone divider, giving at least two complete reload
periods at the slowest value.
The direct traces exposed three behaviours that ordinary musical periods concealed: divider zero is
one rather than the discrete chip's 1024, the power-on latch is tone-channel-2 attenuation, and noise
control writes reset the LFSR but preserve divider phase/polarity (except pitched mode synchronising
its next edge to tone 3). Unit tests now guard each boundary without requiring the external oracle.

## Native YM2612 differential status

`tools/run_ym_native_diff.py` builds the portable core and a separately supplied, pinned Genesis Plus
GX MAME-derived YM2612 source as two test executables. It applies the same controlled register trace
and compares their unresampled integer outputs. The reference source is a development input only and
is not part of the player build.

At the current checkpoint, all 797 controlled 65,536-sample profile/value traces are bit-identical for:

- all algorithms 0–7, including the one-sample internal MEM routes;
- feedback 0–7;
- every detune 0–7 at all 32 key codes, and every multiplier 0–15;
- every total level 0–127, every four-operator key mask and every stereo pan state;
- all eight octave blocks and representative F-number values on both sides of each high-bit boundary;
- every attack, first-decay, second-decay and release rate, every sustain level, and the 12-bit
  EG-counter wrap;
- all four operator rate-scale settings at every one of the 32 key codes, across attack, decay,
  sustain and a mid-trace key-off/release;
- FMS 0–7, AMS 0–3 and all eight enabled LFO rates, including rate zero;
- all eight enabled SSG-EG shapes during fast cycling, slow attack and key-off/release,
  including hold, alternate, inversion and phase reset;
- channel-3 special mode with three distinct operator-frequency layouts plus its disabled baseline,
  and all FMS depths 0–7 while those independent frequencies are active;
- CSM with Timer A periods of 1, 2, 16 and 256 native samples;
- a composite Timer A/B status trace covering start, stop, reset, overflow and flag-enable changes;
- four deterministic dynamic traces covering mid-note operator/rate/algorithm/key writes, live SSG
  shape changes, channel-3 special-frequency and LFO changes, and repeated FM6/DAC handoffs;
- eight reproducible stress seeds spanning all six channels and every implemented operator, frequency,
  key, channel, LFO, special-mode and DAC register family;
- three changing DAC streams and the discrete YM2612 ladder output;
- the baseline carrier tone.

The direct traces exposed and now guard errors that song-level comparisons largely concealed: the
missing MEM route in algorithms 0–3/5, the hardware EG counter's 4095→1 wrap, swapped channel-3
special-frequency routing, incorrect SSG-EG hold/inversion/phase-reset details, slow-attack
transitions and inverted key-off attenuation, whole-F-number rather than per-bit LFO-PM truncation,
OFF-state inversion after a live SSG rewrite, simplified key-code scaling on mid-note rate writes,
decay-threshold clamping, LFO-rate-change restart semantics, raw SSG inversion loss on live shape
writes, slow-attack SL=0 routing, the effective-rate 60/61 versus 62/63 attack boundary, and CSM key
timing and retrigger behaviour around Timer A overflow.

## Output reconstruction

The renderer schedules YM samples and PSG transitions at exact rational master-clock positions. A
generated 256-phase, 15-tap Q15 reconstruction filter is applied to per-voice deltas, followed by the
same 511/512 DC-removal pole used by the oracle output path. Coefficients are independently generated
from an 11-tap Kaiser low-pass plus a symmetric five-tap held-DAC response; no emulator coefficient
table is copied. An internal 44.1 kHz stream is delivered to 44.1, 48 or 96 kHz with deterministic
rational linear interpolation so the audible bandwidth does not change with the host rate.

Two output streams advance through that reconstruction in the same pass. Clean FM stems contain the
panned channel sample before the YM2612 ladder offsets; PSG stems are already linear. The `digital`
profile sums those ten clean streams exactly before final 16-bit clipping. The default `ym2612`
profile sums a parallel FM stream with the discrete per-channel ladder quantisation verified by the
native chip differential, plus the same PSG streams. Profile switching is state-preserving because
both streams advance continuously. A one-second default-render PCM digest and native/WebAssembly
parity guard the profile boundary; a direct rebuild of checkpoint `ba16952` also produced byte-identical
default WAVs for all 19 listening fixtures. This profile does not yet claim to model a particular
console revision's downstream analogue low-pass or output amplifier.

The difficult algorithm-7/feedback-7 ROM fixture at 44.1 kHz currently measures, against the MAME
oracle, approximately:

- 0.984 time-domain correlation after ROM transport alignment;
- 0.000 dB AC level error;
- 0.99998 magnitude-spectrum similarity;
- 0.00075 normalised spectral convergence error.

High-feedback time correlation is not expected to remain sample-exact after independent fractional
reconstruction because tiny sub-sample phase differences decorrelate the chaotic waveform. The native
chip trace is nevertheless bit-identical, so spectrum, level and listening tests are authoritative for
that case.

The same full song-level matrix can now align the optional Nuked OPN2 oracle from its matching
register key edges when the development trace hook is placed before the oracle's FM-core selection.
At 44.1 kHz NTSC, deterministic profiles typically reach 0.9991–0.99999 correlation. Sustained
profiles' roughly -0.27 dB level offset is consistent across parameters and reflects the two output
models rather than a sequencer error. The rate-15 release remains 0.99916 correlated and -0.093 dB
in its key-off window. Feedback 7 is the expected exception: its cycle-sensitive waveform reaches
0.9774 correlation, 0.99336 magnitude-spectrum similarity and -0.216 dB. No compensating gain is
applied without a hardware capture establishing which console/output path should be the target.

The ROM's reset/menu/player handshake also leaves the YM2612 global envelope generator at a stable
non-reset epoch before the first song note. A one-time native-state probe measured counter 3339,
subcycle 1 at the first four-slot key-on in both forced regions. Advancing the reset portable core by
9,462 silent native samples for NTSC or 9,461 for PAL recreates that epoch without rendering the boot
delay. With register-event window alignment, the deliberately slow `attack-4` fixture measures
0.999987 correlation and +0.0005 dB NTSC, and 0.999769 and +0.0008 dB PAL. The full attack/decay
survey remains approximately 0.9998–0.99999 correlated, while native chip traces remain exact.

Representative PSG results at 44.1 kHz are 0.99998 absolute correlation for a tone and at least
0.99988 for fixed-rate periodic noise. After separating the hidden counter-state age from the next
edge phase, fixed rate-0 white-noise sequence alignment is 0.99989 NTSC and 0.99991 PAL over one
second, with magnitude-spectrum similarity above 0.99995. PSG amplitude is derived from the console
reference mix (2800 maximum at 150% preamp, or 2100 peak for a bipolar stem), rather than an
empirical `/16` approximation.

## ROM/song matrix

`tools/run_fidelity_matrix.py` defaults to the oracle's direct 44.1 kHz rate and reports correlation,
lag, frequency error, AC level, magnitude-spectrum similarity, spectral convergence and centroid
error. With `--trace-align`, an externally instrumented MAME or Nuked oracle and the portable player
both record chip writes, and FM windows are anchored to the first matching musical key-on. Release
profiles use the corresponding following key-off. This avoids the amplitude-dependent onset error
that otherwise makes slow attacks appear several decibels wrong. PSG-only profiles retain
audio-onset alignment because they have no YM2612 key event.
For branch-local work, `--reference-source ../player/genmddj-player.c` builds the oracle host in
the matrix's temporary directory and records both source and executable hashes. This prevents a
previously built host from silently applying timing calibration from another branch.

Current smoke coverage includes every FM algorithm, high feedback, detune, multiplier, FMS, AMS,
attack/decay/release, PSG tone and both noise families. The full matrix expands every numbered value.
The controlled release fixture also pins the separate light-workload scheduler class visible in
v0.20. Its first key-on is cycle-exact at 559,842 master cycles NTSC and 559,543 PAL relative to
engine entry. The following finite-gate key-off is within three cycles of the ROM in NTSC and two in
PAL, replacing the former 29,097-cycle-long and 113,672-cycle-short spans. This correction is scoped
to one plain FM track because applying that phase globally regresses the independently
verified dense and DAC-active traces. With key-off alignment, release rate 8 now reaches 0.999946
correlation and +0.011 dB NTSC, and 0.999965 and +0.005 dB PAL. The deliberately shortest rate-15
tail reaches 0.998287/-0.152 dB NTSC and 0.997038/-0.600 dB PAL; at that duration a one- or two-audio-
sample reconstruction boundary remains visible even though the register gate is effectively exact.

## Performance and bounded memory

`make performance-test` exercises both dense `all-ten` and DAC-active `wave-mixed` fixtures. It times
native WAV rendering, WebAssembly playback including Int16-to-Float32 conversion, and WebAssembly
offline rendering including the stereo mix plus all ten little-endian stem copies. On the development
Apple M5 MacBook Pro, recent repeated 60-second validation runs remained above 59x, 53x and 44x real
time respectively, comfortably above the design budgets of 20x native, real-time browser playback and
3x browser mix-plus-stems.

A separate 180-second DAC-active WebAssembly streaming pass leaves the linear memory buffer unchanged
at 17,170,432 bytes and retained 1,240 additional JavaScript heap bytes after collection in the recorded
run. The C render path performs no allocations; the browser allocates only fixed 8,192-frame transfer
blocks, and the production WAV sink writes each block before requesting the next. The benchmark asserts
fixed WebAssembly memory, no more than 8 MiB retained JavaScript growth, and the speed floors above.

`make sanitizer-test` runs the complete player and Web API suites under native UndefinedBehaviorSanitizer,
then renders 60 seconds of dense DAC-active audio. The same C core is compiled to WebAssembly with both
AddressSanitizer and UndefinedBehaviorSanitizer for the full rate/region mix-and-stem parity matrix plus
a separate 60-second DAC-active ten-stem render. This supplies address coverage without relying on the
development macOS AddressSanitizer runtime, which is not usable for this allocation-heavy binary.

`make browser-test` now supplies the production-surface Chromium gate. In an isolated temporary
profile it loads the actual page, WebAssembly module and module worker; rejects a malformed song and
recovers with a valid one; changes rate, region, output model and voice mask; starts and stops Web
Audio playback; completes a 0.1-second mix plus ten-stem streaming export through a genuine browser
filesystem handle; validates all eleven RIFF/WAVE headers and exact byte lengths; then cancels a
30-second export and proves its partial files were removed. The test profile's Origin Private File
System replaces only the native directory picker, so the production worker, streaming sinks and
structured-cloned `FileSystemDirectoryHandle` path remain under test.

## Hardware recording comparison

`tools/compare_audio.py` now accepts the integer PCM formats normally produced by recorders:
8/16/24/32-bit mono or stereo at arbitrary rates. When rates differ, both inputs are analysed at the
lower rate after a zero-phase 32-tap windowed-sinc conversion. An exact FFT cross-correlation searches
every permitted sample lag after automatic or manually supplied onsets and reports inverted polarity
rather than hiding it. Channel selection, clipping fractions, raw and level-match gain, pitch,
time-domain correlation, normalised magnitude spectrum, convergence and centroid metrics are
available as stable text keys or JSON. An optional second lag window isolates relative capture or
transport drift in samples and parts per million. `tests/test_audio_compare.py` guards all PCM widths,
stereo selection, a 777-sample inverted/attenuated capture, 96-to-48 kHz conversion, known 100 ppm
second-window drift and the JSON CLI. This prepares a reproducible measurement path; it does not
replace the still-required hardware takes.

## ROM chip-write checkpoint

The native player can expose every logical YM2612/SN76489 write with a master-cycle timestamp.
`tools/compare_write_traces.py` aligns event identity independently from timing and has a
trigger-aware `dac-play` mode. Its `--dac-segments` report independently compares every complete
`$2B`-arm-delimited DAC interval, including relative arm phase, byte count, positional differences
and content hashes. The deliberately open final interval is excluded, preventing capture duration
from masquerading as a synthesis mismatch. A temporary development build of the pinned external
Genesis Plus GX core records the same CSV schema at its Z80/PSG write boundary; auxiliary timer,
bus and CPU rows are ignored by the comparator and that instrumentation is not part of the player
or repository.

Current extracted-write evidence is:

- WAVE now reproduces the cold centre-buffer interval, phase advance and delayed 68k buffer
  publication directly. Fresh reset-after-SRAM traces establish that the Z80 enters the tight loop
  with one Timer-A status bit already pending while the free-running timer's next overflow remains a
  separate event. With that distinction modeled, the first complete trigger-to-rearm DAC value stream
  is byte-exact for all 71 NTSC and 70 PAL writes. The first rearm is cycle-exact on NTSC and differs
  by 45 master cycles on PAL. The first 10,498 post-initializer values are byte-exact in both regions,
  retain the ROM's characteristic 3,780-cycle median and interval families, and accumulate only
  22,950 NTSC / 39,300 PAL master cycles of endpoint displacement (under 0.75 ms) across roughly
  53.6 million cycles. Repeated rebakes are no longer represented by a
  single mutable buffer: each precomputed 68k snapshot is queued until its ROM-derived ordinary,
  row-advance, post-redraw or cold-start publication phase. The first 20 static arm writes are within
  66,495 master cycles of the ROM, rather than drifting by several hundred thousand cycles.
- A second WAVE oracle drives volume, warp, fold and pitch LFOs simultaneously, so delayed-publication
  mistakes cannot hide behind an unchanging buffer. Its baked snapshots independently match the ROM's
  32-byte buffers and pitch increments. The single-WAVE scheduler now derives the variable 68000 work
  from the actual LFO triangle/clamp branches, data-dependent signed/unsigned multiply timings, warped
  source indices, fold reflections and crush shift counts. The first 16 NTSC arm writes are within
  18,420 master cycles of v0.20, down from 48,870 before this model; the newly pinned PAL sequence is
  within 47,085 cycles. An additional all-shaper oracle activates every one of the six software LFOs,
  non-identity DRIVE, both FOLD paths and variable-count CRUSH, keeping its first 16 arms within 57,795
  NTSC / 48,195 PAL cycles. At 48 kHz, fresh 0.75-second MAME comparisons reach 0.812646 correlation,
  -0.002 dB AC-level error and 0.964746 magnitude-spectrum similarity in NTSC; PAL reaches 0.810965,
  +0.029 dB and 0.971923. The moving vibrato target differs by only +1.20 Hz NTSC and +1.25 Hz PAL in
  the estimator. A few isolated arms still select an adjacent rotating-Z80 poll before recovering on
  the following publication. Macro-table and multi-track WAVE paths retain their separately measured
  complex-workload baselines: those classes were captured from already-modulated stress songs, so
  charging the single-voice delta there would count the same 68000 work twice.
- A dense contention oracle runs five FM voices, modulated WAVE on F6, three PSG tones and noise at
  once. Its first 182 musical YM writes are byte-exact in the same 92/60/30-write clusters; their start
  phases differ from the ROM by 3,210, 44,175 and 1,410 master cycles. Its first 11 PSG writes are
  also byte-exact and stay within 16,500 cycles. The first 16 WAVE arms stay within 172,500 cycles under
  that load. Its 0.75-second mix is 0.792 correlated with 0.0035 dB
  AC-level error, 0.963 magnitude-spectrum similarity and only 0.59 Hz spectral-centroid error.
- The first complete KIT playback window is byte-exact at all four rate settings: 3,107, 1,554,
  778 and 6,212 compared writes respectively. A second rate-1 hit is also exact. Normal rates now
  reproduce the ROM's 4,815/4,800-cycle data paths and characteristic 7,710–8,415-cycle mailbox gaps;
  half rate reproduces alternating 5,115/3,645-cycle paths, including 5,100-cycle carry cases. The
  initial SCB publication, cold FM key-off list and delayed natural centre park are now modeled. The
  four complete first-play endpoints differ from the ROM by only 15, 15, 15 and 45 master cycles;
  mean-period error is at most 0.00038%. Trigger-aware segmentation prevents centre-value parks and
  the next song-loop hit from being mistaken for a truncated sample.
- A five-row rate-3 KIT retrigger fixture now exercises sample-mailbox replacement while the previous
  hit is live. All five common DAC windows are byte-exact with the ROM (1,208, 560, 1,070, 1,041 and
  6,212 writes), and every arm is within 137,058 master cycles (about 2.57 ms). This guards delayed
  mailbox copying,
  BUSREQ hold, rotating dispatch and old-sample lifetime instead of treating each hit as an isolated
  cold start.
- A WAVE -> FM6 -> KIT -> WAVE -> FM6 ownership fixture guards 54 consecutive `$2B` control writes,
  including both DAC disables and every intervening re-arm. Their port/value stream is exact and the
  largest phase error is 87,519 master cycles (about 1.6 ms); the two disables differ by 12,086 and
  11,974 cycles. The contended 36-write FM6 patch remains byte-exact and begins within 25,000 cycles
  of the ROM. Its rate-1 KIT payload and centre park are also byte-exact for all
  1,554 reference writes. This trace exposed a significant ROM lifetime rule now reproduced by the
  player: disabling DAC for FM6 does not destroy the resident Z80 WAVE job, so a later WAVE mailbox
  publication can legitimately re-arm DAC mode.
- A delayed-command ownership fixture combines `D03` WAVE, `D02` KIT, `D01` WAVE and delayed FM6
  with simultaneous F1/F2/PSG Sound Control Block work. Its complete 719-event musical YM stream and
  65-event PSG stream are byte-exact against v0.20 after the independent boot prefixes; their
  portable durations differ by 0.177% and 0.095% respectively. Across six complete phrase loops,
  every FM6 DAC-stop interval now contains the ROM's full 52 WAVE/KIT arms. The seven stop positions
  stay within 26,670 master cycles across a 344-million-cycle window, and the delayed rate-1 KIT
  payload is exact for all 1,554 ROM bytes. This exposed a distinct inherited KIT-to-WAVE
  publication class: the prior-frame rebake, note-trigger bake and same-frame rebake are three real
  mailbox publications, so the middle one must not replace the first before its rotating Z80 poll.
- A WAVE table-command fixture now guards the ROM's separate advance and command gates. Its complete
  343-event non-DAC musical YM stream is exact, including all 336 hidden-FM `$4E` carrier values, and
  its portable duration differs by 0.049%. WAVE VOL/TSP columns advance normally while B/E/R/S are
  rejected because WAVE keeps `c_keyon` clear. Two pre-KIT WAVE common windows of 279 and 249 bytes,
  the first 3,107 KIT rate-0 bytes and the first 52-byte WAVE window after returning from KIT are
  exact, proving that the rejected S/B rows do not leak into DAC playback.
  Ordinary WAVE/KIT-to-WAVE/KIT notes also no longer invent FM6 key-offs: a physical key-off is
  emitted only when the ROM's FM key shadow was actually on before DAC ownership changed.
- A complementary FM-to-DAC table fixture proves the accepted side of that gate. An active F6 FM
  table installs `B03` and `S02`, then the song changes the lane through WAVE, KIT and WAVE instruments
  whose stored defaults are both zero. All 203 available post-prewarm musical writes are exact, the
  first stable WAVE window is an exact 250-byte ROM window from bank 3, the KIT hit reproduces all 778
  bytes of the established rate-2 ROM payload, and the second WAVE still contains only the two baked
  bank-3 levels. The WAVE-to-KIT and KIT-to-WAVE transitions are within 51,000 master cycles of the
  ROM across the 64.5-million-cycle ownership span. This guards the ROM's persistent per-channel
  `B`/`S` state across synthesis-type handoffs, rather than only testing either command in isolation.
- A combined phrase-A/G/T fixture switches a modulated WAVE among three tables while selecting and
  flattening three mutable groove slots. It exposed a second v0.20 phrase-row side effect: nonzero T
  leaves its clamped integer frame duration in `d0`, so the shared note path treats duration 1..63 as
  its row index and can read a later phrase. Before modeling that lookup, the longest common musical
  block covered only 306 of the ROM's 1,048 events. All 1,048 post-prewarm musical YM writes and all
  35 post-boot PSG bytes are now exact. Their endpoint displacement is 709,530 and 658,335 master
  cycles respectively over about 608 million cycles (at most 0.117%); after the first eight WAVE
  arms, every 32nd arm remains within 78,810 cycles (about 1.5 ms).
- A second command-register fixture completes the audit of phrase handlers which reuse `d0`. E leaves
  its attack nibble as the note/instrument lookup row on every hardware track, while FM O leaves its
  physical track index; M and V deliberately remain negative controls because their B4 path uses
  `d2`. Before the two missing redirects were modeled, only a 167-event YM block and 13 PSG bytes
  matched. All 791 available post-prewarm musical YM writes and all 38 post-boot PSG bytes are now
  exact. Endpoint displacement is 167,550 and 200,580 master cycles respectively (at most 0.052%),
  and every 32nd WAVE arm after warm-up remains within 103,830 cycles (about 1.9 ms).
- A modulated-WAVE plus PSG-GROUP fixture cycles T1 through all seven GROUP modes, including two
  phrase-C chord masks, while the DAC mailbox rotates. It exposed that the provisional player wrote
  T2/T3's independent states and then overwrote them with GROUP, producing 3,497 PSG writes where the
  ROM's active capture had 149. GROUP is now substituted before each slave's physical shadow
  comparison. All 149 post-boot PSG bytes and all seven post-prewarm musical YM writes are exact;
  PSG endpoint displacement is 148,110 master cycles over 226,417,710 (0.065%), and every eighth
  WAVE arm through the first complete GROUP cycle remains within 90,540 cycles (about 1.7 ms). A
  pitched-white-NOISE companion also matches all 929 post-boot PSG bytes, proving that NO's later T3
  divider and mute intentionally follow GROUP's T3 publication; endpoint displacement is 47,850
  cycles over 233,046,225 (0.021%), with sampled WAVE arms within 80,190 cycles.
- FM channels now use the ROM's cold-start patch budget and per-channel register shadow. Every note
  immediately restores `$B0`, all four operator total levels (carriers first, then `$B4`, then
  modulators), while no more than two previously unseen 26-register patches and their key-ons are
  completed per sequencer tick. The dense six-FM-channel fixture emits the ROM's exact 217-event
  port/address/value subsequence after the ROM's independent prewarm patch, split into the same
  97/60/60-write work clusters. A stable restrike reduces to the six live-state writes instead of
  incorrectly rewriting the complete patch every frame.
- PSG tone and ordinary noise reproduce the ROM's complete 11-byte song-start sequences, including
  default period/control writes for inactive channels. Pitched noise rate 3 now drives and mutes T3
  every frame as the ROM does. Its current one-second audio comparison is 0.999986 correlated, with
  0.0027 dB AC-level error and effectively zero frequency error.
- The generated `all-ten` fixture produces non-silent output on all ten physical stems and its mix is
  the exact clamped sum of those stems. A six-second `long-echo` register capture now reproduces all
  3,562 post-boot musical YM writes in the v0.20 ROM reference byte-for-byte. It crosses the 64-entry
  delay ring more than four times and covers silent-tap updates, first-use patch publication, stable
  retriggers, release edges, unequal tap delays/reductions and stereo F2/F3 ownership. Across that
  matched stream the portable duration is 286,722,175 master cycles versus the ROM's 286,731,225,
  a 0.0032% mean-period difference. The corresponding five-second audio has 0.99929
  magnitude-spectrum similarity, 2.23 Hz spectral-centroid error and -0.240 dB AC-level error;
  residual event-phase drift keeps unaligned long-window time correlation at 0.426. The existing
  three-second routing render proves all seven unrelated stems remain silent. Native and WebAssembly
  renders are sample-exact for the demo, dense all-ten and ordinary/edge echo cases (mix plus every
  stem). A separate single-tap, one-tick, full-volume centred FM fixture matches all 1,880 ROM writes
  after the same 26-write prewarm prefix, with 0.0018% mean-period error. A dual-tap boundary fixture
  combines a same-tick tap (`0`) with delay `255` (the ROM's masked ring index makes this 63 ticks),
  opposite stereo pans and reductions 0/15; all 3,560 post-prewarm ROM writes match with 0.0161%
  mean-period error.
- A single-tap FM echo pitch-sweep fixture matches all 2,292 post-prewarm musical YM writes. Each
  delayed trigger reloads the target's full sweep before its first `$A5/$A1` pair, then republishes
  the decaying pitch while held. It also guards `hold_tick` ordering on the input: the gate reaches
  zero before the frequency-resend decision, avoiding one final stale `$A4/$A0` pair. The matched
  span is 286,718,260 portable versus 286,736,925 ROM cycles (0.0065% short).
- A two-tap PSG echo fixture likewise reproduces every one of the ROM's 154 active SN76489 bytes
  after its four independent boot mute writes. This exposed the ROM's destructive reduction rule:
  tap attenuation is written back into the live AHD level every tick, producing the cumulative
  `B6 B9 BC BF` and `DA DF` ladders rather than a fixed output-only offset. Over the matched stream,
  portable duration is 279,570,360 master cycles versus 280,263,570 for the ROM, a 0.248%
  mean-period difference. Its aligned four-second audio has -0.020 dB AC-level error, 0.99593
  magnitude-spectrum similarity and 7.74 Hz spectral-centroid error. Native and WebAssembly renders
  are sample-exact, the mix is non-silent, and only T1/T2/T3 stems carry audio. PSG single-tap mode
  additionally matches all 116 ROM bytes after four boot mutes at 0.352% mean-period error; the
  same zero/255-delay and 0/15-reduction boundary pair matches all 115 post-mute ROM bytes at 0.247%.
- A modulated PSG echo companion proves that echo ownership suppresses only the target phrase, not
  the fixed physical channel's `compose_ch` pass. Its target continues SWP, VIB and TRM while delayed
  notes restart and destructively reduce the AHD envelope. All 2,452 post-boot PSG bytes match
  exactly; the matched span is 286,804,825 portable versus 286,806,225 ROM cycles (0.00049% short).
- The PSG `R 32` oracle reproduces all 30 active ROM bytes across repeated phrase loops. PSG
  retriggers now advance the existing envelope first, arm the next attack without prematurely
  clearing its live level, then destructively apply accumulated R attenuation every tick. This pins
  the ROM's `96 9C 99 9F 9C 9F` restart/decay ordering and preserves its rule that a table-volume
  override bypasses envelope-domain R attenuation. The matched portable duration is 177,415,920
  master cycles versus 178,088,880 for the ROM, a 0.379% mean-period difference.
- A modulation companion combines `R 32` with simultaneous SWP, VIB and TRM. It confirms that R is
  not a complete note trigger: only the AHD envelope restarts, while the hidden tone period and both
  LFO phases continue uninterrupted. All 1,427 post-boot PSG bytes match exactly; their span is
  179,282,965 portable versus 179,275,605 ROM cycles (0.0041% long).
- The matching FM `R 32` oracle reproduces all 166 active musical YM writes. Accumulated R decay is
  now folded into the live carrier-volume path, forcing all four carrier TL writes before each
  key-off/frequency/key-on sequence while leaving table-volume overrides dominant. The matched
  portable duration is 176,526,225 master cycles versus 177,110,925 for the ROM, a 0.331%
  mean-period difference.
- A pitch-swept FM `R 32` companion reproduces all 236 post-prewarm musical YM writes. Each
  retrigger returns through the same `compose_fm` trigger path as a fresh note, restoring the full
  sweep depth before its single key-off/frequency/key-on sequence; decay resumes on the following
  tick. The matched span is 179,189,545 portable versus 179,192,055 ROM master cycles, only 0.0014%
  short.
- A signed-TSP FM table fixture alternates roots near both ends of the note table and repeatedly
  drives their effective pitch below 0 and above 95. All 1,272 post-prewarm musical YM writes match,
  proving that v0.20 clamps FM to the nearest endpoint instead of retaining the preceding hidden
  period as its PSG path does. The matched span is 179,175,415 portable versus 179,175,645 ROM
  master cycles, a 0.00013% difference.
- A physical-lane fixture deliberately places TONE-shaped data on F1 and FM-shaped data on T1 and
  NO. Although these are not documented instrument/channel pairings, `.gmdj` records can contain
  them and v0.20 dispatches by the track's fixed `c_type`. The portable player now does likewise:
  all 62 musical YM events and all 145 available post-boot PSG bytes match. Their matched spans are
  within 23,402 and 32,162 master cycles of the ROM respectively.
- The fixed-cluster PERC `R 32` oracle reproduces all 319 active musical YM writes. PERC now emits
  its own live Q/X/O/U layer, loads the referenced base patch only for a newly seen PERC instrument,
  sends the four channel-3-special frequencies only on triggers or active pitch modulation, and
  reasserts the base `$B2/$B6` after each frequency block. This removes twelve redundant writes per
  unmodulated engine tick. Matched portable duration is 176,583,375 master cycles versus 177,157,305
  for the ROM, a 0.325% mean-period difference.
- The pitched PERC per-note-table oracle reproduces all 2,890 post-prewarm musical YM writes from the
  ROM capture. It varies the phrase root, `C` operator mask, operator multiplier/detune and positive,
  negative and zero table TSP while deliberately changing the ignored table VOL byte. This exposed
  a one-tick latch error: the portable first strike keyed only three operators and applied operator
  4's pitch on the following tick. The newly advanced table row is now latched before the strike, so
  its operator-4 `$A6/$A2` pair and four-operator `$28 = F2` key-on are simultaneous. PERC also keeps
  table VOL disabled as the ROM does. Matched portable duration is 177,462,270 master cycles versus
  178,035,285 for the ROM, a 0.323% mean-period difference. Matching the ROM's physical channel-3
  mode lifetime raises its aligned half-second audio correlation from approximately 0.008 to 0.996;
  magnitude-spectrum similarity is 0.99989 and spectral-centroid error is 0.53 Hz. A two-second
  window remains at 0.940 time correlation because the small sequencer-period error accumulates
  oscillator phase while the spectrum remains effectively unchanged.
- An isolated PERC pitch-sweep oracle captures a less intuitive v0.20 lifetime rule. PERC loads and
  decays `c_psweep` on every trigger even though `perc_freq_send` does not add the offset to any of
  its four frequency words. Each non-zero decay step still satisfies `compose_fm`'s resend guard and
  republishes the identical 12 operator-register writes plus `$B2/$B6`. All 476 post-prewarm musical
  YM writes match exactly; the portable span is 179,229,710 versus 179,210,160 ROM master cycles, a
  0.0109% difference. A companion `R 32` fixture verifies that every retrigger restores the full
  counter before the first block: all 770 post-prewarm writes match, and its 179,242,490-cycle
  portable span differs from the ROM's 179,245,950 cycles by 0.00193%.
- A PERC phrase-`L` oracle establishes the parallel hidden-counter rule. The glide is armed from the
  preceding and new logical notes, but `perc_freq_send` still ignores the resulting offset. Each
  decay step nevertheless republishes the unchanged 14-write Channel 3 block. All 1,458 musical
  writes after the ROM's 26-write prewarm match exactly; the portable span is 172,792,207 versus
  172,733,580 ROM master cycles (0.0339%).
- A PERC/WAVE mailbox oracle alternates F3 between fixed PERC and ordinary FM while WAVE holds the
  Z80 driver in its tight DAC loop. It establishes a source-confirmed v0.20 quirk: `ch_freq_send`
  changes only the 68K `CH3_SPC` mailbox flag, and `scb_arm` folds that flag into the cached Timer-A
  clear. Standalone PERC therefore makes no physical `$27` write; with DAC active, every observed
  write is `$15` or `$55`. The portable player matches the full seven-transition mode sequence
  within 400,000 master cycles, all 258 active musical YM writes byte-for-byte, and the ROM's
  108,275,955-cycle musical span within 118,965 cycles (0.110%). The same fixture guards the ROM's
  logical patch shadow: switching ordinary F3 back to PERC re-sends its referenced base patch even
  when the same base was physically resident.
- A complementary PERC/KIT mailbox oracle repeatedly replaces the F6 sample while F3 alternates
  between PERC and ordinary FM. It covers the boundary where the preceding sample has naturally
  parked before a tracker tick publishes both a new KIT mailbox and a 36- or 48-write Sound Control
  Block. v0.20 publishes the KIT job first and therefore re-enters the tight DAC loop before draining
  the later FM block. The portable player now preserves that ordering instead of incorrectly starting
  the SCB on the relaxed path. All 258 active musical YM writes and the first 2,244 DAC bytes are
  byte-exact. The twelve sample arms stay within 233,109 master cycles (about 4.35 ms), all seven
  channel-3 transitions stay within 226,857 cycles, and the 108,657,450-cycle portable musical span
  differs from the ROM's 108,474,795 cycles by 0.168% rather than 0.895%.
- A looping ordinary-FM table oracle combines table VOL/TSP with live Q/X/O/U/M/V/Y changes and an
  enabled hardware LFO. All 1,355 musical writes after the ROM's independent 26-write prewarm patch
  match byte-for-byte. This exposed three coupled errors hidden by isolated state tests: the portable
  player physically patched/keyed the note before `env_ch` and `table_cmd`; it collapsed live X and
  table VOL into one shadowed value; and it suppressed the ROM's repeated table-VOL and frequency
  pairs. Ordinary FM and PERC now keep logical row routing in `advance_ch` order but publish their
  physical YM blocks at each channel's later compose point. Carrier/modulator classification uses the
  stored instrument algorithm, transient Q/X/O/U writes precede a new stored full patch, table
  commands feed the same tick's chord/bend/retrigger state, and FM key-ons remain deferred until all
  channels have prepared. The matched duration is 177,410,835 portable versus 178,006,980 ROM master
  cycles, a 0.336% mean-period difference.
- A stacked FM pitch oracle combines instrument sweep, table TSP, table C/F/P and a later phrase `L`
  across repeated note changes. It exposed that v0.20 calculates a new glide solely from the old and
  new logical note F-numbers, re-expressing the old pitch in the destination block; the most recently
  emitted frequency is not the source because it already contains every other pitch layer. All 1,272
  post-prewarm writes now match, with a 179,175,415-cycle portable span versus 179,181,030 ROM cycles
  (0.00313%). A cold companion confirms the reset edge: `c_note=$FF` clamps to note 95 when `L` is on
  the first note. Its complete 252-write stream matches, and the spans differ by 27,062 master cycles
  (0.0157%).
- TONE `L` uses the preceding hidden `c_period`, not the last period sent after vibrato, fine pitch,
  chord or bend. A stacked PSG fixture combines SWP, VIB, table TSP, C/F/P and a later phrase glide;
  all 1,272 post-boot reference bytes are an exact portable prefix, with spans differing by only
  7,255 master cycles (0.00405%). A cold companion captures the first-note edge where `c_period`
  begins at zero and `hold_tick` advances the glide before its first physical write. Its complete
  203-byte stream matches, with a 16,387-cycle span difference (0.0189%).
- A looping PSG table oracle combines table VOL/TSP with C/F/L/P/X/R across repeated motifs and
  phrase restarts. All 468 PSG bytes after the ROM's four boot-mute writes match byte-for-byte, and
  their corresponding event times remain within 62,325 master cycles (about 1.16 ms). This exposed
  two PSG-specific ordering rules hidden by isolated command tests: `env_ch` first advances and
  latches table pitch/level and the AHD state, then `table_cmd` changes live command state, then
  `hold_tick` advances chord/bend/retrigger/gate/slide/delay, and one final `compose_ch` publishes the
  result. A newly reached table `C` row therefore rebuilds the table period with the preceding chord
  phase before the command resets that phase. The matched prefix duration is 178,122,000 portable
  versus 178,092,045 ROM master cycles (0.017% long).
- Two same-pass table-delay oracles isolate the physical consequence of that order. `D01` expires in
  the first `hold_tick`, after an instant attack has reached peak but before any PSG compose, so the
  only first-tick volume byte is the reset/muted `$9F`; all 13 post-boot bytes match and the
  86,679,937-cycle portable span differs from the ROM's 86,676,270 cycles by 0.0042%. `D02` first
  publishes peak `$90`, then `$9F` on expiry and `$90` when attack advances on the following tick;
  all 14 bytes match, with an 86,697,262-cycle portable span versus 86,679,600 ROM cycles (0.020%).
  The player now has one source-ordered PSG state pass and one physical compose rather than an early
  phrase-trigger write plus a collection of delayed-trigger exceptions.
- A complementary table-`E` oracle reaches a new attack slope on the second tick of an already
  running slow attack. The old slope owns that tick because `env_ch` precedes `table_cmd`; the new
  one begins on the following tick. All 33 available post-boot ROM bytes are an exact portable
  prefix, and the 233,024,785-cycle portable span differs from the ROM's 233,001,135 cycles by
  0.010%. This prevents a future refactor from making table envelope changes one tick early.
- A cold `L04` plus table-`D02` fixture pins delayed TONE retrigger semantics. `note_trigger` invokes
  the ROM's `slide_arm` again when the delay expires; because the originating phrase `L` latch is no
  longer set on that later pass, it deliberately cancels the glide and publishes the base period.
  All 16 post-boot PSG bytes match, with an 86,697,262-cycle portable span versus 86,682,510 ROM
  cycles (0.017%).
- Two extreme-`P` oracles prove signed pitch accumulation rather than relying on ordinary musical
  rates that do not reach the endpoints quickly. The ROM saturates `c_pfine` at +127 and -127;
  wrapping the C value had made the pitch jump to the opposite direction on the second tick. For
  both `P7F` and `P81`, all 328 available post-prewarm FM writes and the complete 11-byte PSG stream
  now match exactly. Their roughly 125.37-million-cycle FM spans differ by 9,854 and 12,014 cycles
  respectively (under 0.01%), and the PSG stream remains stable instead of emitting 356 spurious
  wrapped-period bytes over the same three-second render.
- A two-note `L80` fixture covers both signs of the hidden slide word on simultaneous FM and TONE
  voices. v0.20 sign-extends the command byte before each 16-bit update, so rates `80`-`FF` move the
  offset away from zero until word rollover rather than behaving as large positive rates. The
  portable helper now performs that signed word arithmetic explicitly and portably. All 480
  post-prewarm FM writes and all 39 post-boot PSG bytes available from the four-second ROM capture
  match exactly; both portable spans differ from their roughly 179.2-million-cycle references by
  21,128 cycles (0.012%).
- An eight-second continuation crosses that rollover and distinguishes accumulator arithmetic from
  physical pitch composition. The 68000 wraps after every word-sized add/subtract before applying
  its signed PSG-period or FM-F-number clamp; using a wider C temporary had instead saturated one
  FM voice at 2047 and one TONE voice at 1023. With explicit word stages, all 1,049 post-prewarm FM
  writes and the complete 21-byte PSG stream match the ROM. Their portable spans are 229,622,509 and
  229,794,784 master cycles versus 229,572,585 and 229,744,860 respectively (both within 0.022%).
- A looping noise-table oracle combines table VOL/TSP with N/X/R, fixed and pitched noise modes,
  retrigger attenuation and repeated phrase starts. All 413 bytes after the ROM's four boot-mute
  writes match exactly, with corresponding event times within 58,050 master cycles (about 1.08 ms).
  The noise voice now preserves the ROM's unusual full-word `c_period` ownership: table pitch first
  replaces it with a tone period, table `N` can override it afterward, and compose compares the whole
  word even though the SN76489 receives only its low three control bits. Tone-3 period/mute writes are
  emitted on every active compose only while the live low two bits select pitched rate 3. The matched
  prefix duration is 178,119,060 portable versus 178,091,940 ROM master cycles (0.015% long).
- A fast-decaying pitched-noise oracle isolates the ROM's compose lifetime after AHD silence. Every
  one of its 622 post-boot PSG bytes is the exact portable prefix, including repeated tone-3
  period/mute triplets while the audible noise level is zero. Their matched span is 179,268,265
  portable versus 179,241,150 ROM master cycles (0.015% long).
- A complementary fast-decaying TONE oracle enables SWP, VIB and TRM simultaneously. All 1,219
  post-boot PSG bytes are an exact portable prefix, with a 179,280,025-cycle portable span versus
  179,265,660 ROM cycles (0.008% long). This exposed that the fixed physical PSG lanes continue to
  compose from instrument slot zero even when their song cells are empty: their invalid note and
  zero `c_period` remain distinct from a real lowest note while SWP/VIB advance hidden state.
- A table-plus-sweep oracle matches all 1,206 post-boot PSG bytes exactly. It verifies the ROM's
  `env_ch` ownership order: table TSP/chord first rebuilds `c_period`, then SWP changes that newly
  selected period once. The player now retains that hidden period directly rather than approximating
  it as a cumulative offset from a recomputed note. The matched span is 179,280,025 portable versus
  179,264,955 ROM cycles (0.008% long); AC level differs by 0.008 dB and magnitude-spectrum similarity
  is 0.992 over the alignment-sensitive 0.9-second modulation window.
- A boundary-crossing companion verifies the other half of the same rule: if table TSP/chord produces
  an effective note below 0 or above 95, `env_ch` preserves the preceding `c_period` and SWP continues
  from it. All 1,258 post-boot PSG bytes match exactly instead of clamping the table pitch to an end
  note. Its matched span is 179,280,025 portable versus 179,263,515 ROM cycles (0.009% long).
- The equivalent NOISE boundary fixture matches all 1,556 post-boot PSG bytes. It exposes the retained
  word simultaneously through the noise control's low three bits and rate-3 tone-period/mute writes;
  the matched span is 179,280,025 portable versus 179,267,430 ROM cycles (0.0070% long).
- The repository demo supplies a less synthetic PSG integration check. All 1,271 bytes after the
  ROM's four independent boot mutes are an exact portable prefix across TONE envelope silence,
  continuously advancing VIB state and repeated phrase-note starts. On a fresh note, the
  portable engine now establishes its base period and advances that tick's modulation before the
  first physical comparison instead of reusing the preceding tick's value. The matched span is
  286,193,109 portable versus 286,110,390 ROM master cycles (0.029% long).
- A phrase-delay oracle matches the ROM's complete 333-write musical stream after its independent
  26-write prewarm. It covers a cold `D03`, immediate-note cancellation, `D02`, a delay crossing a
  row boundary, `D01`, `D00` preserving an older countdown, and D on an empty row retriggering the
  already prepared voice. Note, instrument, transpose, slide and macro-table state are now committed
  during row advance, while only the physical trigger waits. Delayed FM strikes restore Q/X/O/U at
  the trigger point, PSG tables keep advancing while their AHD voice is silent, FM tables hold but
  still latch their current row, table D no longer re-transposes/restarts the note, and an immediate
  later note clears the old countdown. The matched duration is 251,805,015 portable versus
  252,801,540 ROM master cycles, a 0.396% mean-period difference.
- The KIT `R 12` oracle now restarts the physical DAC from the progressively quieter pre-shifted
  sample pools and replaces gain 5+ strikes with the ROM's two-byte centred sample. The first six
  gain states have exact ROM/candidate common windows of 334, 334, 334, 336, 283 and 2 DAC bytes.
  Its 16 arm writes remain within 119,874 master cycles (about 2.24 ms) of the ROM after modelling the
  distinct hold-tick publication phase, first-strike cost and the first retrigger after a row redraw;
  the previous generic KIT-note timing missed one arm by 650,649 cycles (about 12 ms).
- The WAVE `R 12` oracle guards the ROM's unusual dual action: every strike restarts the audible WAVE
  envelope while the uncleared generic trigger also composes the hidden FM6 voice behind DAC mode.
  The first 116 active port/address/value events are byte-exact, including the first 26-register
  patch decoded from the WAVE record, 15 frequency/key-on sequences, cumulative carrier writes and
  15 following shadow key-offs. Those releases now enter the next eligible Sound Control Block from
  the ROM-equivalent per-track logical key shadow rather than bypassing the driver through a synthetic
  180,000-cycle timer. A replacement trigger's leading off consumes the preceding shadow; the first
  non-triggering compose pass emits one release. This retains causal ordering under contention and
  charges the key-off's real tight-loop work. The
  matched register span is 25,789,650 portable versus 25,724,520 ROM master cycles (0.253% long),
  with individual relative event error bounded by 158,190 cycles instead of recurring roughly
  600,000-cycle early releases. Across the four-second capture, 34,816 aligned DAC bytes match
  (99.87% of the ROM stream); mean-period error improves from 0.197% short to 0.129% long and timing
  RMS from 570,022 to 410,061 cycles. The 203 WAVE-arm edges improve from 585,930 to 94,484 cycles
  RMS, and every-eighth-arm regression anchors the whole available capture.
- A four-second F6 ownership stress oracle alternates WAVE `R`, normal WAVE, KIT and ordinary FM.
  All 753 comparable musical YM events are byte-exact, including 62 hidden FM6 key-ons and 71
  key-offs; the portable span is 177,519,306 versus 177,830,190 ROM master cycles (0.175% short).
  This specifically guards against publishing a stale shadow release between a frequency pair and
  its deferred key-on. The same scenario on F1 is independently byte-exact for all 753 events
  (177,539,940 versus 177,841,995 cycles, 0.170% short), proving the shadow belongs to each logical
  FM track rather than to the physical DAC lane alone.
- A normal-groove FM6 patch-budget oracle now collides an already resident WAVE job with two fresh
  F1/F2 patches on each DAC-to-FM row. All 650 portable musical YM writes form the ROM's exact stream
  after its independent 26-write prewarm prefix. This exposed four coupled lifetime rules: DAC
  ownership changes at `note_trigger` even when FM6's patch waits; WAVE's reused envelope reads the
  full overlapping FM hold byte; an active-WAVE trigger and same-frame rebake collapse through the
  rotating counter mailbox; and an already resident FM note tail waits when the SCB has crossed the
  ROM's 64-write limit. A crowded handoff now also preserves the resident WAVE job's first eligible
  rotating-mailbox poll: the later buffer copy replaces the stale publication before it can create a
  false arm. All 122 `$2B` control values in the ROM capture are exact, including four complete
  stop/re-arm windows. A complete BUSREQ capture now supplies the assertion, grant and release phases
  for every SCB and WAVE copy in this fixture, plus its exact cold arm, Timer-A sample phase and
  settled raster grid. The control positions remain within 76,037 master cycles (about 1.42 ms), with
  26,582-cycle RMS error, and all four DAC stops remain within 26,704 cycles. The matched musical
  duration is 119,996,940 portable versus 120,026,235 ROM master cycles (0.024% short).
- The no-DAC Sound Control Block path now drains through a bounded Z80-style scheduler instead of
  applying a frame's writes simultaneously. It reproduces the ROM's 2,940-master-cycle PSG byte
  spacing, 4,260-cycle PSG-to-YM handoff, and part-dependent YM spacing (5,535–5,790 cycles). The
  three dense-FM work clusters consequently have the ROM's exact internal durations: 546,750,
  334,245 and 331,230 master cycles. It now also models when `engine_tick` reaches `push_scb` and
  when the completed 68K mailbox copy becomes visible to the Z80. In the six-FM/four-PSG `all-ten`
  fixture, all 217 post-prewarm musical YM writes remain byte-exact and the F1/F2, F3/F4 and F5/F6
  cluster starts and 3,436,695-cycle cold-patch duration are cycle-exact against the v0.20 ROM.
  Before publication latency and cold-clear raster phase were included, the later clusters were as
  much as 471,436 cycles (about 8.8 ms) late. Additional one-through-six-FM traces keep the same
  boundary within 8,989 cycles. A channel-output diagnostic established that all six raw YM streams
  are bit-identical for the complete available 17,179-sample comparison window once the continuing
  v0.20 chip clock is aligned. The portable NTSC start now preserves that measured YM sample phase
  and advances the muted PSG through its 146,531 hidden pre-song steps, retaining divider polarity,
  noise-LFSR state and the next 240-cycle edge without emitting the ROM boot delay. Against a fresh
  44.1 kHz oracle render, the dense ten-voice mix reaches 0.9930 time-domain correlation over 0.9 s,
  0.99960 magnitude-spectrum correlation, -1.19 Hz spectral-centroid error and +0.022 dB AC-level
  error. Isolated 0.25 s FM and PSG checks reach 0.99923 and 0.99871 correlation respectively.
- A forced-PAL v0.20 trace independently measures a 33,969,514-master-cycle hidden player offset.
  The portable PAL start therefore begins both native chip clocks 86 cycles from their next edge
  and silently advances the PSG by 141,494 steps. After accounting for the PAL first-redraw workload,
  the first 228 dense-fixture musical writes align with the ROM: 168 are cycle-exact after removing
  the boot offset and the remaining 60 differ by 45 master cycles. The same 0.9-second mix
  reaches 0.99698 time-domain and 0.99954 magnitude-spectrum correlation, +0.012 dB AC-level error
  and +12.36 Hz spectral-centroid error. Across the 20-profile PAL smoke matrix, ordinary FM tones
  reach at least 0.99978 absolute correlation except the chaotic feedback-7 case (0.97354), PSG tone
  reaches 0.99997, and the two sampled noise profiles reach at least 0.98206. The separately measured
  post-overrun PAL VBlank grid also makes the dense fixture's next song-loop F1 cluster cycle-exact;
  the time-domain correlation remains 0.99683 when the comparison window is doubled to 1.8 seconds.

The sequencer clock is now the ROM's physical VBlank schedule rather than an unconditional ideal
frame counter. Instrumented v0.20 program-counter traces partition interrupt entry/tail, engine work,
SONG-grid redraw, cold clear and pending-interrupt re-entry costs. Ordinary grooves catch up to the
physical grid after a long redraw. Groove 1 redraws on every row and therefore re-enters immediately
after each overrun, making UI and active-track workload audibly affect tempo exactly as on the ROM.
The light 16-row FM fixture's first 20 key-ons stay within 62,608 master cycles, and the ten-voice
WAVE/KIT/FM6 stress fixture's first 20 DAC-control values remain exact. After correcting DAC-note
key-shadow writes, the current complete non-DAC register stream and single real key-off are exact;
the complete dense control stream and its rotating-mailbox timing family are now pinned against a
fresh reset-after-SRAM capture. A separate three-track cold-WAVE/patch-budget trace guards the boundary
where an accumulated 123,000-cycle handler error would miss a pending VBlank and add almost a full frame;
the first two immediate re-entry starts now agree within 206 clocks and the settled raster edge is exact.

The DAC-active path remains distinct. While a KIT or WAVE is playing, the portable scheduler now
models the ROM's tight Z80 loop: Timer-A DAC feeds have priority; each non-feed pass executes at most
one PSG, YM or rotating-mailbox unit; port-dependent YM paths retain their different costs; PCM
pointer/remaining carries affect pass length; Timer A behaves as a single pending flag rather than an
overflow queue; count-scaled, queued 68k BUSREQ jobs publish heavy SCBs without collapsing later
snapshots; and WAVE buffer copies serialize behind the matching SCB. Cold idle-FM key-offs and the PCM
natural-stop instruction tail are included. The generated
`tests/test_tight_scheduler.py` regression pins the independently extracted NTSC and PAL static-WAVE
byte digests, timer phases, interval histograms and first rearm, plus static/modulated/mixed WAVE arm
phases, the mixed 182-write digest and all four complete KIT digests,
together with their characteristic timing families. It also pins the dense non-DAC `all-ten`
register digest, three startup cluster phases and total cold-patch duration; five live KIT row retriggers, all
16 arms and the six gain/mute windows of a KIT R-command sequence, the full first-pass hidden-FM
WAVE R-command stream, the WAVE-table VOL/TSP stream and rejected command bytes, the complete
first-second WAVE/FM/KIT ownership handoff control stream, the
normal-groove patch-budget collision, and light/dense groove-1 missed-VBlank streams.
The ordinary-groove all-ten-track `wave-mixed` fixture now extends that dense coverage across its
complete available capture rather than only the first sixteen arms. Its cold 182-write musical
prefix and eleven-byte PSG prefix remain exact. Instrumented comparison of all 139 physical WAVE
requests gives a 6,125-master-clock maximum error, 778-clock RMS error and 214-clock mean absolute
error. A dedicated status/verbose-update capture places the first post-reset native sample 5,415
clocks after the cold arm with Timer A at counter four. Enabling that sampled state reduces the full
DAC-arm maximum from 68,490 to 63,842 clocks and its mean absolute error from 22,181 to 21,161. The
first post-cold WAVE request was then found 56 clocks before the ROM's Timer-A reset instruction,
despite being nearly cycle-exact in isolation. Moving it to the measured side of that instruction
and retaining an already-planned Timer-A clear when a later WAVE bus hold interrupts a feed reduces
complete arm RMS/mean-absolute error again to 17,018/10,364 clocks with a 64,528-clock maximum. The
first arm remains exact at cycle 307,766. The early third-rebake assertion now selects the measured
instruction boundary before its pending feed, and the captured 60-clock post-release tail correction
keeps that feed in phase without shortening the physical buffer copy. Later captured boundaries
re-anchor discrete Timer-A sample phases; preserve already-issued clears and feeds; retain the
measured dispatcher tails around grants at PCs `$00DB`, `$012F`, `$0141` and `$0142`; defer one
sample-phase change until the affected WAVE arm; and place the PC `$0148` request in the correct feed
pass. All 108 complete intervals in the independent 109-arm timer/status capture, totaling 19,028
DAC bytes, are byte-exact. The longer 139-arm timing series has RMS/mean-absolute/maximum error of
6,772/1,846/47,222 clocks. This
guarded class models its four observed SCB payload sizes, physical copy spans,
signed shaper/bake work, loop-trigger cost, Timer-A seed, instruction ordering and settled raster
phase as one unit. It
is deliberately not used after a WAVE owner, table, bank, retrigger, echo or groove change.
It now also pins delayed WAVE/KIT/WAVE/FM6 handoffs over six complete loops, including every one of
the 319 control values, all 52 arms per stop interval, the full musical/PSG streams and an exact KIT
payload. A same-tick PERC/KIT collision additionally pins the ordering between a new sample mailbox
and its following SCB after the old sample has parked. Initial activation, ordinary repeated rebakes,
live KIT replacement, delayed and ordinary WAVE/FM/KIT ownership changes, PERC mode changes under
both WAVE and KIT, and FM patch-budget contention are regression guarded through their complete
available control traces. The fresh 122-value patch-budget control stream remains within 76,037
master cycles with 26,582-cycle RMS error while its values and ordering are exact.

Direct instrumented BUSREQ captures separate 68000 publication timing from the later Z80 mailbox
observation. Across static, four-LFO, fully shaped and track-count single-WAVE fixtures, the modeled
buffer publication is within 334 master clocks of v0.20 and the first DAC arm is within five clocks.
The player now carries ROM-extracted instruction-boundary templates for the WAVE feed, PSG and YM0 service
passes, all five empty mailbox rotations, SCB arm and WAVE arm. A validated WAVE request is deferred
until the exact current-instruction grant, the remaining pass is halted until the aligned release, and
a mailbox copy completed before PC `$018D` can extend the current empty rotation into `wave_arm`.
The recurring six-PSG-byte SCB request uses the same grant/release mechanism and PC `$0175` observation
boundary. The ordinary four-LFO fixture's worst first-window arm error consequently fell from 51,430
to 14,986 master clocks on NTSC and from 19,735 to 3,853 on PAL; its first 10,000 NTSC DAC bytes now
differ from the ROM at 136 positions instead of 741. The static fixture's second arm is within 16
master clocks of the fully traced ROM.

Full PC tracing also corrected a previously mislabeled WAVE observation edge: PC `$018D` starts at
2,235 clocks into the empty WAVE rotation, not 2,055. Treating the intervening instruction as though
it had already read `WV_TRIG` assigned some valid grants to the next rotation. Correcting that boundary
reduces the PAL four-LFO fixture from 417 to 296 differing DAC bytes in the first available 9,049-byte
ROM window while retaining its 3,853-clock arm bound; NTSC's already-unaffected 136-byte result stays
unchanged.

Fresh verbose Timer-A captures now complete the fully shaped one-track F1 path rather than enabling
its physical WAVE grant in isolation. In both regions the first post-arm status read at 4,425 clocks
sees counter three and its reset write lands at 4,905. The next native YM sample is regional: 4,968
clocks on NTSC and 5,196 on PAL. Pairing that measured state with the already accurate 68000
publication and instruction-boundary grant reduces the fresh NTSC 3,600-byte post-centre DAC window
from 38 differing positions to four. An earlier, slightly longer 3,951-byte NTSC capture improves
from 49 to eleven differences. Across the 21 fresh NTSC arms, RMS and mean-absolute timing error fall
from 30,191/24,106 to 16,039/7,173 master clocks; the 65,572-clock maximum remains inside a tightened
66,000-clock guard.

PAL additionally preserves the feed which was already pending when an instruction-boundary BUSREQ
halts the Z80 before its Timer-A reset. Synthesising a second forced feed at release had advanced both
the DAC and rotating mailbox incorrectly. The PC trace now covers resume tails, native Timer-A
sample/counter corrections, completed-pass rotation, delayed idle transitions and forced feed bursts
whose pending instructions differ from the broad whole-pass templates. They are selected from
physical state—pass kind, grant offset, request-to-grant slack, mailbox rotation and sampled Timer-A
counter—rather than from rebake ordinals. The first 10,000 post-centre DAC bytes are now byte-exact
instead of differing at 542 positions. A Timer-A clear already in flight at PC `$00E3` now completes
on its original instruction timeline while the following DAC write remains held. Later PC `$00DD`
and `$00DF` captures preserve respectively a zero status already loaded into the accumulator and a
reset that has not yet executed. A later PC `$00D8` boundary retains both its 139-clock release tail
and captured Timer-A counter, while three PC `$012C` captures retain their distinct measured
post-release tails. PC `$01B8` additionally restores the mailbox rotation captured under BUSREQ;
PC `$00E6` and `$0148` resume on the measured side of a native Timer-A sample instead of adding or
losing four feeds. The longer prefix also separates two otherwise identical PC `$00DB` states by
their native-sample phase, completes a later PC `$00E3` clear at its measured request-relative
cycle, and converts an apparent empty-WAVE PC `$0144` hold back into its physical pending-DAC
continuation. Measured PC `$01B8`, `$0132` and `$0129` remainders then remove isolated final-feed
errors without changing the already-aligned publication schedule. Later PC `$00E3`, `$0136`,
`$0141` and `$00DB` captures preserve their issued reset/DAC state, while the loop-trigger PC
`$01A2` capture resumes the physical C=2 wave-off mailbox path, and PC `$0163` discards a
provisional feed after hardware has already captured zero. Across all 1,476 arms, including a
one-row SONG loop and later
LIVE/CONT bar services, maximum, RMS and mean-absolute timing errors fall from
65,914/12,397/6,046 to 461/117/84 master clocks, guarded independently at 500/125/100.

A complete 30-second comparison now has no arm outside the 500-clock bound. Longer sustained PAL
alignment remains open because the independent capture ends after arm 1,475, rather than because a
known later divergence is hidden by a shorter retained window. The class requires the
measured 12,180-cycle shaped workload on F1 with no table, bank override or retrigger, so isolated
shapers and other owners retain their independently guarded phases.

Three new isolated oracle fixtures vary DRIVE, FOLD and CRUSH independently. Across their first 8,000
DAC bytes, the current guarded model differs from v0.20 at 32/50, 4/10 and 31/12 positions respectively
on NTSC/PAL. Their first sixteen arm sequences are pinned separately, so a later combined-shaper gain
cannot conceal a component regression. `tools/analyze_busreq_trace.py` now classifies physical BUSREQ
windows and the Z80-RAM bytes copied inside them. The resulting SCB captures distinguish PSG-only,
prebuilt-YM and under-bus global-LFO paths (including the observed 161 clocks per PSG byte and 490 per
prebuilt YM triple), but those raw copy costs are not yet enabled outside the validated six-byte PSG
class and five-track seven-byte companion: publication phase and grant phase must both pass the
regional fixture matrix first.

A full BUSREQ-history capture now supplies the previously missing YM port-1 service template. Its
taken branch at PC `$0225`, port-1 write at 3,375 clocks and common epilogue end at 6,030 are modeled as
instruction boundaries, rather than treating a request during that pass as an unclassified hold. The
BUSREQ analyzer also relates each request to engine entry at PC `$5D3C` and WAVE rebake at `$6376`.
Five-track and ten-track GROUP captures then independently resolve the six-PSG-byte assertion as a
171,962-clock fixed scan plus 8,400 clocks per active track. Enabling that phase only for the already
validated six-byte request class reduces the NTSC PSG-prefix endpoint error from 71,279 to 46,484
master clocks and the forced-PAL error from 202,544 to 121,064. The corresponding sampled WAVE-arm
maximums also remain non-regressive (137,149 to 137,134 NTSC and 248,809 to 248,794 PAL); a new PAL
GROUP regression pins its 69-byte PSG prefix and first 97 arms. A groove-1 ten-track companion also
locks the complete first 332 musical YM writes and 180 PSG bytes while its cold five-channel port-1
patch list overlaps the next GROUP publication.

The adjacent seven-PSG-byte request is now instruction-aware for its independently captured
five-track phase: PC tracing places the assertion at 215,012 master clocks after engine entry and the
request-to-release span at 3,409 clocks. This moves the NTSC PSG-prefix endpoint from 46,484 clocks
early to 43,801 clocks late, improves its sampled WAVE-arm maximum from 137,134 to 131,704 clocks,
and reduces the PAL PSG-prefix error from 121,064 to 106,874 clocks. Enabling the same physical hold
for the ten-track groove-1 phase changed a rotating-mailbox opportunity and worsened its arm maximum
from 154,066 to 205,081 clocks, so that distinct dense phase deliberately remains on the prior
effective-hold path rather than masking the regression with a wider tolerance.

The analyzer now counts row-advance and table-HOP control-flow markers between engine entry and each
request. In a twelve-second table-transport capture, all 657 one-register FM6 table publications are
therefore separated into 483 ordinary requests at 146,608 clocks, 162 HOP requests at 147,672 clocks,
and twelve otherwise identical requests carrying the emulator's 28-clock bus-phase displacement.
Every copy spans 3,003 clocks; the HOP path's added 1,064 clocks is thus measured independently of
the later YM write. The matching engine-exit marker bounds complete ordinary handlers at
252,973–255,745 clocks and HOP handlers at 254,807–256,837; the analyzer reports those ranges without
folding their small bus-phase variation into separate workload classes. A byte-for-byte repeat of
the complete instrumented capture identified the upstream dependency: the generic cold raster phase
left the follow-up redraw just before a physical VBlank and caused one additional engine pass. The
existing active-track phase measured from reset-after-SRAM WAVE captures now also applies to the
validated four-track table class. Paired with the exact one-register request, this reduces the
matched musical endpoint error from 901,415 to 84,189 master clocks, the PSG endpoint error from
940,575 to 89,404, and the table-register timing RMS from 937,978 to 77,620. The paired 32-byte WAVE
request asserts 98,280 clocks after that SCB assertion and spans 8,512 clocks; enabling both physical
grants together reduces the sampled WAVE-arm maximum from 176,940 to 73,905 clocks and its mean
absolute error from 97,009 to 23,055. The regression uses the repeated capture's active streams and
tighter timing bounds, so either removed physical grant or the extra engine pass cannot return
unnoticed.

The same capture now classifies all 22 row-advance SCBs rather than treating them as one generic
dense request. Their assertions separate the cold row, PSG trigger, resident/fresh F1, table-HOP,
nonzero-T mutation and same-row WAVE-trigger costs. Twenty-one assertions match the capture exactly
and the remaining bus-phase variant differs by 14 master clocks. Five earlier trigger-time WAVE
assertions are exact. The following sustained WAVE assertion uses the measured SCB copy length plus
the actual 68000 LFO/bake branch cost and stays within 910 clocks of all 22 references. This reduces
the musical endpoint error again, from 84,189 to 58,914 clocks, its timing RMS from 123,461 to 56,692,
the PSG endpoint error from 89,404 to 28,459, and the table-register timing RMS from 77,620 to 58,755.
The sampled WAVE-arm maximum/RMS also improve from 73,905/33,196 to 68,655/30,290 clocks. Regression
bounds are consequently 70,000 clocks for the musical duration, 45,000 for PSG and 72,000 for sampled
arms.

A subsequent Timer-A status capture resolves the table class's cold DAC phase without altering the
chip core. The ROM samples Timer A on each 1,008-master-clock YM update, reloads its five-sample
counter, and retains one sticky status bit. The portable scheduler now reproduces all 83 Z80 passes
from the first WAVE arm through the first row request, uses the engine-entry epoch for physical bus
release alignment, and clears the sampled status only when the reset write actually executes. This
last detail matters when BUSREQ lands between the status read and reset write: predicting the clear
at pass-planning time caused later feed and mailbox decisions to use future state.

The same physical trace shows that sustained row bakes are timed against the ROM's full-volume
baseline even while the envelope changes sample amplitude. Retaining the signed, data-dependent
68000 MULS delta reduces all 22 WAVE assertion errors to 0–84 master clocks before Z80 instruction
grant quantisation. Enabling the row SCB and WAVE grants together reduces the twelve-second musical
and PSG duration errors to 22,110 and 2,145 clocks. The first WAVE arm is exact at 203,649 clocks;
the 22 sampled long-span arm errors have 38,179-clock RMS and a 75,345-clock maximum. The duration
bounds are therefore tightened to 25,000 and 5,000 clocks. The arm guard is 76,000 clocks: a small
increase over the earlier pass-level maximum, retained explicitly alongside the tighter endpoint
checks rather than hidden by a broad tolerance.

A separate status capture resolves the 12,180-cycle NTSC one-track modulated-F6 workload: the first
status read sees counter three and the next native sample lands 5,388 master clocks after the cold
arm. Enabling the sampled timer only for that exact, non-table/non-override/non-retrigger workload
first reduced the available 3,931-byte DAC comparison from 328 mismatches to 75. A follow-up BUSREQ
capture resolves the recurring six-PSG-byte SCB publication phase: ordinary requests occur
153,355–153,594 clocks after the event and groove-advance requests at 183,443–183,622. The anchored
model puts all fourteen captured assertions within 218 clocks, while a measured 68-clock adjustment
makes the first sustained WAVE assertion exact. The same DAC window now differs at only 36 positions.
The first sixteen arm errors fall to a 19,138-clock maximum and 6,889-clock RMS; across all 21 fresh
reference arms they remain within 50,443 clocks with 15,130-clock RMS, permitting a tighter 51,000-
clock NTSC guard. A new lighter F6 fixture has counter five and a 4,692-clock sample phase and pins
10,000 DAC bytes plus sixteen arms in both regions, preventing it from entering the fully shaped class.
Applying only physical post-KIT grants to the static handoff fixture instead increased its control
maximum from 132,656 to 143,231 clocks, proving that class still needs its 68000 request phase and
timer lifecycle converted together rather than being enabled piecemeal. A longer fresh trace now
provides that missing pair. The regular-row, unshaped one-track F6 return asserts its first two WAVE
requests 128,716 and 364,784 clocks after engine entry and uses a 105,264-clock following phase. At
the first post-KIT arm, the next native sample is 4,467 clocks away and Timer A is at counter four.
Those measurements are enabled as one guarded NTSC class with physical instruction grants.

The trace also exposed a state error hidden by the previous effective phase: copying a fresh WAVE
mailbox does not set the Z80 driver's `D_PLAY` flag. The portable scheduler was therefore advancing
several WAVE values before `wave_arm` consumed the trigger after the KIT had parked. Suspending only
this converted class until the arm makes its first 53 available DAC bytes an exact prefix of the
ROM's 55-byte window. The first post-KIT arm error falls from 30,932 to 813 clocks, and the complete
54-control fixture improves from a 132,656-clock maximum and 66,198-clock RMS to 69,589 and 29,048
clocks. The same trace places the first cold F6 rebake request 238,057 clocks after the initial arm.
Applying that independently complete request edge reduces the full control RMS again to 26,228
clocks without regressing the maximum, now 69,574 clocks. The cold status capture separately reports
counter three and a 4,908-clock next-sample phase. That phase is now enabled only alongside the
matching first arm, cold SCB copy, sustained WAVE request, handler-work and VBlank-entry classes.
The first 13 arms then remain within 73 master clocks of the ROM. The following FM6 takeover now
uses its captured 39,368-clock engine-to-request phase and 42,124-clock request-to-write path, moving
that DAC-disable from 42,997 clocks early to 69 clocks late. The complete fixture falls to 67,648
clocks maximum and 23,266 clocks RMS. One captured feed pass crosses the emulator's audio-
frame flush: its post-boundary Timer-A write is processed before the flush and that native interval
is exposed again afterward. The scheduler reproduces the extra counter step only when the modeled
pass actually straddles that boundary. R-command retriggers and table/bank/ownership changes
permanently disqualify the static class, and the first FM6 DAC-disable returns its retained WAVE job
to the prior post-handoff timer model. The resulting first post-KIT arm is 3,689 clocks from the ROM
and retains the exact 53-byte DAC prefix.

Instruction-exact WAVE grants are enabled only for end-to-end validated paths. The table class above
qualifies ordinary/HOP and row-advance 32-byte WAVE grants, plus their paired one-register or complete
row SCB publication. The plain one-track NTSC F6 cold and post-KIT classes now qualify their sustained
WAVE requests as well, the fully shaped one-track F1 path qualifies its measured workload, and the
all-ten-track `wave-mixed` class qualifies every observed SCB and WAVE request while its exact topology
remains valid. Macro-table/bank overrides, delayed handoffs, PAL ownership changes and other
unclassified multi-track paths retain their prior effective-hold model until their remaining
data-dependent WAVE request phases are extracted. Those guarded cases can therefore still show
control-write errors up to roughly 200,000 clocks; their established payload ordering and
musical-register regression gates remain unchanged. The next timing step is extending the same
request/grant/release model to those other WAVE-buffer classes, not retuning already-correct SCB or
WAVE publication offsets.

## Command behavior checkpoint

All documented A-Z phrase commands now have focused portable behavioral assertions. The state cases
guard split nibbles, signed parameters, value masks and live command persistence; structural cases
guard hop, iteration, transpose, cut and deterministic probability outcomes. `T` is checked against
the ROM's integer NTSC/PAL duration formulas, including its zero-parameter no-op. `N` is checked at
the emitted PSG latch boundary rather than only through internal state.

Table automation is tested in a fresh player for every accepted command: B-F, K-S, U-V and X-Y.
A, G-J, T, W and Z are independently confirmed not to execute from table rows. Interaction coverage
combines a phrase gate override, advancing table automation and a rejected global table command.
It now also overlaps a table `D03` expiry with `K05`, then follows it with `E`, `R`, a second `D`
and `K00`. This exposed the ROM's pass-wide `k_set` latch, deferred patch-shadow invalidation and
separation between an FM retrigger's physical key write and the logical key state. All 2,157 musical
YM writes after the ROM's independent prewarm are an exact portable prefix; the endpoint differs by
35,464 master cycles over the four-second reference capture.
A separate three-channel collision changes F1/F2 to two unseen patches while F3's `R11` tail is
waiting behind the resulting SCB budget. The portable composer now leaves the logical key and hold
countdown under `note_trigger`/`hold_tick` ownership while only the physical patch, pitch and key tail
waits. All 1,652 post-prewarm ROM writes are an exact prefix, within 19,155 master cycles at the
endpoint of the four-second capture.
A companion fixture alternates three fresh patches and gives F3 `HLD=0`, so its logical gate expires
while the third physical patch/key tail is still deferred. The portable shadow no longer emits an
impossible key-off before that key-on; all 1,857 post-prewarm ROM writes are exact, with 38,249
master cycles of endpoint displacement across the available reference stream.
A third collision puts table `K00` on F3's fresh note after F1/F2 have consumed both patch slots.
The logical kill now leaves the already armed physical trigger intact and suppresses its shadow off
until after publication. The complete 546-write ROM stream is exact, with 15,857 master cycles of
endpoint displacement.
A fourth collision changes F3 from ordinary FM to a new PERC instrument after F1/F2 have spent both
fresh-patch slots. PERC now traverses the same `patch_done` and `YM_CAP` decisions as every other
`compose_fm` trigger: its dirty live-register prefix remains on the crowded tick, but its referenced
base patch, four-operator special-frequency block and key tail publish together on the next one. All
568 available post-prewarm ROM writes are exact. The endpoint differs by 13,892 master cycles over
174,107,730 reference cycles (about 0.008%). Companion `HLD=0` and table-`K00` oracles each match all
691 available writes through the shadow key-off after physical publication; endpoint displacement is
6,254 cycles for finite hold and just 59 cycles for table kill over roughly 185 million. Native and
WebAssembly output remains sample-identical for all three cases.
A related pitched-PERC oracle changes the table chord to `C47` after the row's logical note route but
before its physical tail can clear the same patch collision. The ROM keeps the already latched root-
only mask (`$28 = $12`) while operator 4 still follows the current table TSP. The portable player now
does the same across all 3,740 available writes; endpoint displacement is 8,025 cycles over
232,892,055 reference cycles (about 0.0034%). This also fixes the corresponding delayed-note and `R`
retrigger lifetime because neither path reruns `perc_note_route` in v0.20.
An independent capacity fixture distinguishes `PATCH_CAP` from `MAXPATCH`: F1 contributes the only
fresh patch, while F2's live X/table activity brings the current Sound Control Block to 51 YM entries
before F3/PERC requests its new base. Deferring there reproduces all 2,094 available ROM writes, with
9,330 master cycles of endpoint displacement over 232,817,415 reference cycles (about 0.004%). This
guards the live-prefix-before-cap ordering as well as the strict `d5 > 48` admission boundary.
FM echo targets now share those same `compose_fm` budgets and physical key-shadow semantics. A
zero-tap collision makes F1, F2 and F3 request one new patch on the same tick: F1/F2 consume
`MAXPATCH`, F3's `c_trig` defers and the following echo replay overwrites it, but the held `c_keyon`
still produces the ROM's direct F3 key-on on the next shadow pass. All 2,105 available post-prewarm
musical writes are exact. The portable endpoint is 69,983 master cycles early over 232,876,920
reference cycles (about 0.030%), while the existing long-, single-, edge-delay- and pitch-sweep echo
streams remain byte-exact.
A companion separates the resident `YM_CAP` branch from that fresh-patch limit. R01 first makes the
old one-tick-delayed F3 echo resident; when F1 changes patch, its 36 writes and F2's 31 writes precede
F3's five live echo writes. The ROM then defers F3's resident key/frequency tail because `d5 > 64`,
and the next delayed instrument edge replaces it. All 3,080 available post-prewarm musical writes
match exactly, with 18,514 master cycles of endpoint displacement over 232,931,130 reference cycles
(about 0.008%).
A third echo collision isolates `PATCH_CAP` from `MAXPATCH`. At its decisive tick, F1 spends the only
fresh-patch slot and contributes 36 writes, resident F2 contributes eight, and F3's five live echo
writes bring `d5` to 49 before it requests the otherwise-allowed second fresh patch. Rejecting that
patch reproduces all 3,482 available post-prewarm musical writes exactly. The endpoint is 29,510
master cycles early over 232,971,690 reference cycles (about 0.013%).
Allowed table commands also require the ROM's active `c_keyon` gate. WAVE keeps that gate clear while
still advancing VOL/TSP, so its table command bytes are deliberately rejected; a complete ROM event
trace guards that exception. An ordinary active FM table now also proves that accepted B/S values
survive later WAVE/KIT/WAVE ownership changes and select the ROM's exact bank/rate streams. These
tests close portable semantic coverage; per-command ROM register
traces remain a separate
fidelity gate. The detailed mapping is in `COMMAND_CONFORMANCE.md`.

The structural-command oracle now combines H/I/J/K/W/Z across three FM voices and T1. It exposed
and guards four ROM sequencing details: only an H-served phrase start increments the v0.20 repeat
counter; an I/Z-suppressed note cancels old retrigger state but must not publish note-local patch
changes; a PSG K gate expires after the current envelope step, entering release on the following
tick; and phrase W accidentally uses its key nibble as the note/instrument row index after changing
the global scale. Against the branch-local instrumented ROM, all 796 musical YM writes after its
independent 26-write prewarm and all 202 PSG bytes after its four boot mutes are exact portable
prefixes. The captures cover every active reference event; the portable eight-second render merely
continues farther because it has no ROM boot delay.

## Remaining fidelity gates

- Retain and extend the 797-trace native YM2612 matrix when adding chip features. Its four targeted
  dynamic schedules and eight deterministic all-channel stress seeds are currently bit-identical;
  new register families or hardware findings should add replayable cases rather than weaken it. The
  1,066-profile native PSG matrix follows the same rule.
- Expand per-command ROM event traces with additional table-command/modulation interaction cases.
  Phrase D now has a complete 333-write post-prewarm ROM stream plus focused phrase/table state
  tests. The FM D/E/K/R interaction additionally has a complete 2,157-write post-prewarm stream,
  including same-pass D/K ordering and retrigger behavior after logical gate expiry. Its separate
  three-channel budget collision guards all 1,652 post-prewarm writes across a deferred R tail.
  A repeated finite-gate collision guards all 1,857 writes when `HLD=0` expires before its deferred
  physical trigger. Table `K00` on a third pending patch is guarded by all 546 writes through the
  later shadow release. PERC/F3 collisions behind two ordinary fresh patches guard all 568 writes
  through an infinite-hold tail and all 691 writes each when `HLD=0` or table `K00` lowers the logical
  key before physical publication. A 3,740-write pitched-PERC collision separately pins the logical
  chord mask before a later table command and the physical table-TSP voice after it. Pitched PERC
  chord masks and per-note table transposition are also guarded by a 2,094-write capacity collision
  which reaches `PATCH_CAP` with only one fresh patch, plus a
  complete 2,890-write post-prewarm ROM
  stream. Looping PSG C/F/L/P/X/R and noise N/X/R table interactions are guarded by all 468 and 413
  post-boot PSG bytes respectively. FM and PSG echo now cover ordinary two-tap, single-tap,
  zero-delay and masked maximum-delay settings, reductions from 0 through 15, centred/opposite-pan
  output, FM pitch sweep, simultaneous PSG SWP/VIB/TRM and three-way FM fresh-patch contention
  plus independent fresh-head and resident-tail saturation through eleven complete ROM streams,
  along with native/WebAssembly mix-and-stem parity.
  The structural H/I/J/K/W/Z fixture now has complete active YM and PSG event-stream coverage.
  Phrase A/G/T interactions now have complete active streams under modulated WAVE, including T's
  duration-as-row side effect and both note-row and rest-row A table switches.
  The same is true for E/O row-word reuse, with M/V retained as non-redirecting controls.
  Preserve those complete prefixes while adding genuinely new command combinations rather than
  splitting the already matched fresh-patch boundary into a redundant fixture.
- Broaden extracted DAC-active timing to uncommon simultaneous rotating-mailbox/BUSREQ combinations.
  Initial publication, repeated static/modulated WAVE, dense WAVE+FM/PSG contention, complete KIT byte
  streams, mid-play KIT replacement, ordinary and delayed WAVE/FM/KIT ownership changes and FM
  patch-budget contention are now regression guarded through the complete available phrase-loop
  captures. PERC/F3 mode changes under continuous WAVE and repeated KIT replacement additionally
  cover the channel-3 flag carried by SCB-arm rotation, including the sample-first publication path
  after an old KIT hit has parked. All seven PSG GROUP modes under modulated WAVE now cover a
  multi-channel PSG publication within that same rotation, including the order-sensitive pitched
  NOISE override of T3. Further fixtures should target genuinely new simultaneous mailbox
  combinations rather than the now-resolved delayed re-arm and PERC-mode paths. The principal known
  timing task is extending the instruction-boundary-aware BUSREQ halt/resume scheduler from validated
  continuous single-WAVE, all-ten-track `wave-mixed` and five-track six/seven-PSG SCB requests to the
  remaining table, handoff, dense-GROUP and unclassified multi-track request classes while retaining
  the exact payload and musical-register gates.
- Perform level-matched listening tests on representative songs and, where available, hardware captures.

Until those gates close, this remains an engineering preview even where current measurements are exact.
