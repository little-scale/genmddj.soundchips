# GENMDDJ Command Conformance

This ledger records the portable player's focused behavioral coverage for the documented A-Z
phrase commands and the ROM-derived table-command scope. It proves portable semantics at observable
state, chip-write or transport boundaries; it does not by itself claim that every command already
has a complete register-event trace captured from the ROM.

| Command | Behavior guarded | Phrase evidence | In table for an active gated voice |
|---|---|---|---|
| A | select/restart macro table | selected table and first latched row | no |
| B | select WAVE bank | live bank nibble | yes |
| C | two-nibble chord/arpeggio | chord value and phase reset; pitched-PERC operator mask; T1 GROUP-CHORD slave offsets in a complete ROM write trace | yes |
| D | delayed note-on / prepared-note retrigger | note/instrument/table prepare immediately while the physical trigger waits; trigger tick consumes the first unit; `D00` is a no-op; later immediate notes cancel older delays; table/rest D retrigger without rebuilding the note | yes |
| E | attack/decay re-slope | independent high/low envelope nibbles and v0.20's attack-nibble phrase-row lookup | yes |
| F | signed fine pitch | negative two's-complement offset | yes |
| G | active global groove | global groove selection | no |
| H | structural hop | current phrase is skipped, transport advances structurally and the served target bumps its repeat count | no |
| I | iteration mask | masked notes are suppressed without publishing note-local FM patch state | no |
| J | repeat-gated transpose | signed-nibble transpose uses the ROM's H-only repeat counter | no |
| K | immediate cut / timed gate | `K00` suppresses/cuts; timed gates count down after the current envelope tick, including PSG release | yes |
| L | slide / portamento | trigger arming and v0.20's sign-extended byte rate / 16-bit offset arithmetic | yes |
| M | AMS | two-bit live AMS value | yes |
| N | PSG noise mode/rate | exact `E6` white-noise/divider latch | yes |
| O | FM pan | independent left/right nibble mapping and FM track-index phrase-row lookup | yes |
| P | signed bend | negative two's-complement rate; cumulative value saturates at -127/+127 | yes |
| Q | algorithm/feedback | independently masked high/low values | yes |
| R | retrigger | decay and period nibbles; FM, PSG, PERC, KIT and WAVE outcome suites | yes |
| S | KIT sample rate | two-bit live sample-rate selection | yes |
| T | flat BPM | integer NTSC/PAL durations, `T00` no-op and v0.20's duration-as-phrase-row lookup quirk | no |
| U | modulator level offset | seven-bit live brightness offset | yes |
| V | FMS | three-bit live FMS value | yes |
| W | scale key/type | independently range-checked global scale values | no |
| X | voice volume | carrier/PSG live level and PSG cap | yes |
| Y | AMS/FMS | split, independently masked modulation depths | yes |
| Z | deterministic probability | zero-probability note suppression with fixed PRNG state | no |

`test_phrase_command_state_a_to_o`, `test_phrase_command_state_n_to_y`,
`test_flat_bpm_command_uses_region_integer_timing`, the structural/gate tests and the instrument-
specific R suites provide phrase coverage. `test_table_command_allowlist_in_isolation` starts a new
player for every table-safe command and proves all eight global/structural commands remain rejected.
`test_gate_override_and_table_command_scope` supplies the interaction case between a phrase gate,
table automation and a rejected global table command.

The v0.20 phrase repeat counter has a non-obvious control-flow quirk which the portable player keeps
deliberately. Ordinary phrase starts, including the first full-song phrase, bypass the counter bump;
only a phrase served through `H` returns through the bump path. Consequently the initial `I`/`J`
test observes virtual repeat index 7 (`0 - 1`, modulo 8), and each later `H` target advances its own
counter. An `I`/`Z`-suppressed row still cancels an older `R` sequence because the ROM sees the new
note byte first, but it does not reset note-local patch, chord, pitch or table layers.

The final column describes the table-command allowlist, not an unconditional execution promise.
The ROM additionally gates every table command on the voice's `c_keyon` state. FM, PSG and PERC
voices can therefore execute the allowed command byte while active. WAVE and KIT deliberately keep
that gate clear: a WAVE table still advances and applies its VOL/TSP columns, including the hidden
FM6 carrier-level writes behind DAC mode, but its B/E/R/S command byte does not execute. The
`wave-table-commands` fixture guards this split with a complete 343-event musical YM stream, all 336
hidden `$4E` values, an unchanged default KIT rate and an unchanged later WAVE bank.
The complementary `table-dac-overrides` fixture starts with an active ordinary FM voice on F6, where
table `B03` and `S02` are accepted, before changing that physical lane to WAVE, KIT and WAVE. Its
complete 203-event common post-prewarm musical stream is byte-exact with v0.20. Both WAVE visits use
bank 3 and the intervening KIT hit has the ROM's exact rate-2 payload, proving that accepted B/S
values are persistent per-channel overrides rather than properties discarded on an instrument-type
handoff. They remain live until replaced or transport state is reset.

`test_delayed_notes_prepare_before_the_physical_trigger`,
`test_immediate_note_cancels_an_older_delay` and
`test_table_delay_retriggers_without_restarting_the_table` distinguish the ROM's prepared voice
from its physical trigger. The `delay-command` oracle additionally pins the complete 333-write
post-prewarm ROM stream for cold `D03`, `D02`, `D01`, `D00`, cancellation and D-on-rest behavior.
The `dac-delay-command` oracle extends that evidence across DAC ownership: delayed WAVE, KIT, WAVE
and FM6 events retain the ROM's complete 719-event musical YM and 65-event PSG streams, exact rate-1
KIT payload, and all 52 rotating-mailbox arms in each of six consecutive song loops.
The `structural-commands` oracle combines H/I/J/K/W/Z on three FM tracks and one tone track. All
796 musical YM writes after the ROM's independent 26-write prewarm and all 202 PSG bytes after its
four boot mutes are exact portable prefixes. These complete active streams cover H-served repeat
counting, accepted/suppressed I/J/Z notes, snapped PSG periods and K's full ordered release. They
also guard a source-confirmed v0.20 W quirk: phrase `W xy` leaves the key nibble `x` in the row
register, so its note/instrument lookup comes from phrase row `x` rather than the command's row.
Table W remains rejected and cannot take that path.

Nonzero phrase T has a related but wider v0.20 side effect. Its integer `1250/BPM` (NTSC) or
`1042/BPM` (PAL) duration, clamped to 1..63, remains in the row register when the shared phrase-note
path resumes. The note and instrument are therefore read from that duration as a row index, which
can cross into one of the following phrase records. `T00` exits before replacing the row register and
does not redirect. The `wave-table-transport` oracle combines this behavior with G-selected mutable
grooves and phrase-A WAVE-table switches: all 1,048 available post-prewarm musical YM writes and all
35 post-boot PSG bytes are exact.

Two shared voice-command handlers also leave observable values in that row word. E leaves its attack
nibble, so phrase E reads the note/instrument at row `x` from `E xy` on FM, WAVE and PSG tracks. FM O
finishes its B4 update with the physical track index and therefore reads row 0..5. M and V use a
different scratch register and retain the actual command row; they are explicitly guarded as adjacent
negative controls. The `phrase-register-clobber` oracle matches all 791 available post-prewarm YM
writes and all 38 post-boot PSG bytes across those four cases.

The conformance state getter intentionally exposes the live values used by these tests. Audio hosts
do not need to inspect them. The pitched-PERC per-note-table case additionally guards the complete
2,890-write post-prewarm ROM stream, including signed table TSP, ignored PERC table VOL and the
four-operator key mask. The PERC/WAVE case guards the separate physical-mode lifetime: v0.20 carries
PERC state in an SCB mailbox flag and only applies it through `$55`/`$15` Timer-A clears while the DAC
loop is active; switching ordinary F3 back to PERC also forces the logical instrument's base-patch
publication. All 258 active musical YM writes and all seven mode transitions are covered. The looping
FM table-modulation case guards all 1,355 post-prewarm ROM
writes while combining table VOL/TSP with Q/X/O/U/M/V/Y and live LFO state. It proves that table
commands execute before hold-tick pitch state and physical note composition, that X and table VOL
remain two ordered writes, that table VOL and frequency pairs repeat every active tick, and that a
new full patch reflects the stored instrument after the transient live layer. A looping FM table
case combining D/E/K/R provides a second complete FM interaction trace. Its 2,157 post-prewarm YM
writes prove that a K reached on the same pass as D expiry supplies the delayed note's finite gate;
E invalidates the stored patch shadow without immediately dumping that patch from a held compose;
and R may physically re-key after logical gate expiry before the following compose releases the key
shadow. A focused state test separately guards the same-pass D/K gate lifetime.
A three-channel extension changes F1/F2 to fresh patches while F3's `R11` tail reaches the ROM's SCB
limit. Its complete 1,652-write stream proves that only the physical FM patch/pitch/key publication
is deferred: logical key and hold state continue to belong to the earlier trigger and hold paths.
A companion `HLD=0` collision matches all 1,857 ROM writes while the logical gate expires before
the physical trigger. It guards the shadow ordering which suppresses an off for a key that has not
yet been queued, then releases the deferred key-on from the following non-trigger compose pass.
A table-`K00` variant matches all 546 ROM writes when the kill occurs after `note_trigger` but before
the third fresh patch can publish. It proves that K stops the logical voice and macro table without
discarding the already armed physical trigger, which is released by the later shadow comparison.
The same lifetime now applies to PERC: a dedicated F1/F2/F3 collision matches all 568 available ROM
writes while F3's dirty live prefix publishes immediately and its new PERC base patch, channel-3
special-frequency block and key tail remain together behind the shared two-patch limit. Logical hold
and table-K state continue independently while that physical tail is pending. The `HLD=0` and
table-`K00` variants each reproduce all 691 available ROM writes through the later shadow release;
the table-kill capture finishes within 59 master cycles of the ROM over roughly 185 million.
A further pitched-PERC collision runs table `C47` after its note has been logically routed but before
the deferred physical tail. The root/chord operator mask remains the one accepted by `advance_ch`,
while operator 4 still consumes the table TSP at physical composition. All 3,740 available ROM writes
are exact, preventing table commands from retroactively changing delayed or retriggered PERC notes.
The distinct SCB-capacity case reaches 51 prepared YM writes with only one fresh patch spent. Its
2,094-write exact ROM stream proves that Q/X/O/U and table volume publish before the `PATCH_CAP`
decision, while PERC's full base/special-frequency/key tail remains pending afterward.
A looping PSG table additionally guards all 468 post-boot ROM bytes while combining table VOL/TSP
with C/F/L/P/X/R.
It proves the PSG-specific envelope/table-command/hold/final-compose order and newly latched table-C
chord ordering across repeated table motifs and phrase restarts. Dedicated `D01` and `D02` table
fixtures match all 13 and 14 post-boot PSG bytes respectively. They prove that a delay expiring in
the first hold pass suppresses the otherwise audible instant-attack write, while a two-tick delay
publishes peak, mute and restarted attack on three successive compose passes. A separate noise-table
`E` fixture matches all 33 available ROM bytes and proves that the old attack slope owns the tick on
which `table_cmd` installs the replacement. A combined cold `L04`/table-`D02` fixture matches all 16
bytes and proves that delayed `note_trigger` calls `slide_arm` again, cancelling the older glide once
the phrase-row `L` latch is gone. Positive and negative extreme-`P` fixtures additionally match all
328 available FM writes and all 11 PSG bytes while proving the ROM's signed -127/+127 accumulation
clamp. A separate noise-table case guards all 413 post-boot ROM bytes for
N/X/R, table pitch, fixed/pitched rate changes and retrigger attenuation. Further complete ROM event
traces remain the stronger pending gate for combinations outside these controlled cases. Echo
coverage additionally includes complete modulated streams: FM target triggers reload pitch sweep and
continue its decay while held, ordinary FM `R` triggers likewise reload their full sweep before one
trigger frequency pair, whereas PSG targets retain their physical SWP/VIB/TRM composition.
Signed table TSP is additionally covered at both FM note-table endpoints: a complete 1,272-write
oracle proves that FM clamps to notes 0/95, while the separate PSG boundary fixtures prove that its
physical period word is retained when an effective note falls outside that same nominal range.
The `L80` edge fixture complements ordinary-rate portamento coverage with both signs of the slide
word: all 480 available FM writes and all 39 PSG bytes reproduce the ROM's sign-extended rate. An
eight-second continuation then crosses the actual word boundary and matches all 1,049 post-prewarm
FM writes plus the complete 21-byte PSG stream, proving that both the accumulator and the later
physical F-number/period expression wrap at their individual 68000 word operations.
