# Validation — 2026-09-16

## 0.1.8 GMI startup bank and indexed recall

`genmddj.gmi` scans the folder beside its external bundle during construction. Natural alphanumeric ordering starts at 0; `preset N` recalls in-memory data, `presetlist` reports the index, and `reloadbank` rescans. Build and package scripts place the 32 factory GMI files beside the external bundles.

All six Release and six UndefinedBehaviorSanitizer suites pass. Reader tests add natural ordering, zero-based listing, uppercase extensions, ignored hidden files/subfolders, recall after deleting the source file, reload after edits, manual-read independence, invalid indices, missing/empty/oversized folders, malformed-file rollback, and preservation of the selected instrument during reload. All three universal bundles pass signature verification, ten help/example patches pass structure/bounds checks, and pinned source hashes remain unchanged.

### Live Max verification

A separate speaker-free patch loaded the fresh `genmddj.gmi.autoload1` development class in Max 9.1.4 on Apple silicon. Startup found all 32 GMI files beside the bundle, and loadbang sent `presetlist` followed by `preset 6`. Max captured the actual outlets into a text file. Count 32, final list entry 31/COWB, selected name BRASS1, source path, completion status, and all 18 integer parameter messages matched the GMI source, including logical operator ordering and omitted pan. The test patch was closed and the existing user patch returned to the foreground unchanged. See `GMI_AUTOLOAD_HOST_VALIDATION.json` for binary/source hashes and scope.

This verifies runtime folder discovery, bank readiness for loadbang, indexed recall and outlet delivery. Reload/failure handling remains covered by standalone tests. The file chooser and Intel Max runtime were not exercised.

### Follow-up: folder persistence, envelopes and slider editor

A second live run used the current sources under fresh `.folderahr2` classes. Max found the YM factory folder, loaded a three-file bank in natural order, and migrated version-1 saved bank data to zero-based slots. Saving and reopening with the custom source folder temporarily unavailable restored all four bank slots, six voice instruments, independent pan settings and all four PSG envelope configurations. The before/after YM text snapshots matched byte-for-byte. The source folder was then restored.

The PSG test recorded 33,280 frames at 48 kHz across all five outputs. All four stems were finite and nonzero during the envelope, and all outputs reached zero in the final tenth of the recording. The mono mix matched the four-stem sum within 8.94e-8 in the float file. The patch had no speaker connection; existing DSP state was left unchanged. Exact stage timing remains covered by standalone tests.

A test copy of the GMI slider example populated its controls from BRASS1 while the YM retained its startup piano settings. A manual click on APPLY then reproduced every BRASS1 parameter on all six voices, including SSG reset, with pan preserved. This validates the actual `route` / `setlist` / multislider / broadcast-message path in Max. The existing user patch was not edited.

See `FOLDER_AHR_HOST_VALIDATION.json` for artifact and binary hashes. Recheck the retained workspace artifacts with `python3 scripts/check_folder_ahr_host.py`. No production code changes were needed for these follow-up checks.

## 0.1.7 separate GMI reader

Adds the non-audio `genmddj.gmi` object, sharing the existing validated GMI decoder. All six Release suites and all six UndefinedBehaviorSanitizer suites pass. Reader checks cover logical operator ordering, native base TL, omitted pan, explicit SSG reset, scalar/list shape, missing/malformed/oversized files, paths containing spaces, previous-state preservation after failed reads, and equivalence between applying all emitted controls and normal all-channel instrument recall for every one of the 32 factory instruments.

All three bundles build for arm64 and x86_64, have the correct executable names and version metadata, and pass signature verification. Three help patches and seven examples pass JSON, connection-reference, unique-ID and horizontal/vertical-bounds checks. The 20 pinned source hashes and 32 original factory-file hashes remain unchanged.

At the initial 0.1.7 release, two computer-use attempts timed out and no new live-host pass was claimed. Outlet delivery and the multislider example were subsequently verified under 0.1.8 above. The file chooser remains untested.

## 0.1.6 instrument recall preserves pan

YM `preset channel slot` ignores the instrument's pan field and preserves each destination channel's configured and native pan bits. Broadcast recall preserves the six independent pan settings. Import/export still retains the file's pan byte, and saving/reopening a Max patch restores its actual channel panning. Whole-object text snapshots retain their existing full-state behavior.

All five Release suites and all five UndefinedBehaviorSanitizer suites pass after updating the former recall/store expectation to retain current channel pan. New bank checks exercise all 16 combinations of file pan and destination pan, all-channel recall, AMS/FMS fields sharing the same register, byte-exact imported-file export, storage of current pan, and saved-state pan restoration. Both universal bundles pass signature verification. Live Max pan recall and persistence were subsequently verified under 0.1.8 above.

## 0.1.5 folder banks and PSG envelopes

All five Release tests and all five UndefinedBehaviorSanitizer tests pass. Both macOS universal bundles contain Apple silicon and Intel slices and pass signature verification. The 20 pinned source hashes and 32 original factory-file hashes remain unchanged. All 32 distributed GMI files match their source sound bytes with normalized display names. Two help patches and six examples pass JSON, connection-reference, unique-ID and vertical-bounds checks.

The bank tests cover zero-based slots, natural alphanumeric filename order, case-insensitive GMI extensions, explicit reload, ignored hidden files/subfolders, validation before replacing the bank, missing/empty/oversized folders, bad-file rollback, all 256 legacy slot migrations, and embedded restoration without rereading the source folder.

The envelope tests cover all four channels, disabled defaults, attack/hold/release timing, early release, explicit retrigger, zero-duration stages, native integer attenuation, base-level preservation, raw register interactions, sample-rate and region independence, block-size invariance, signal gate priority, stage-duration latching, and settings serialization. Envelopes operate through native PSG volume writes; the pinned chip core is unchanged.

### Max host check completed under 0.1.8

The dedicated speaker-free test patch is `build-folder-ahr-host/externals/folder-ahr-test.maxpat`, generated by `scripts/make_folder_ahr_host_test.py`. Initial attempts were blocked by the locked Mac. A later run with the current sources and fresh `.folderahr2` classes completed factory-folder discovery, folder ordering, version-1 migration, native bank/envelope save/reopen, and five-output envelope audio checks. See the 0.1.8 follow-up above and `FOLDER_AHR_HOST_VALIDATION.json`.

## 0.1.4 instrument banks

All four Release tests and all four UndefinedBehaviorSanitizer tests pass. Both macOS universal bundles build and pass signature verification. The new bank suite checks every factory file, source-to-compiled sound bytes, GMI operator order, byte-exact import/export, all-channel recall, independent MIDI pitches and velocities, note-off identity, global-setting isolation, configured versus signal TL, per-instance bank isolation, tracker metadata retention, SSG-EG persistence and export refusal, malformed inputs, empty/out-of-range slots, queue admission rollback, and a complete 256-slot serialization round trip. The 20 original pinned source hashes and 32 factory-file hashes verify unchanged.

### Max save/reopen verification

Computer use on Max 9.1.4 / Apple silicon verified the native Max adapter using the fresh development class `genmddj.ym2612.bank1~` to avoid Max's previously loaded production binary. The production package uses the agreed unsuffixed name.

A separate test patch recalled factory BRASS1 on all voices, edited operator 2 attack, stored channel 2 into slot 33, imported a GMI into slot 34, recalled it on channel 3, and set NTSC plus LFO enable/rate. Max saved 34 bank slots and six channel instruments in a 76-atom `bankdata` attribute. After closing, a check copy retained that saved object data and replaced only the test's loadbang setup connection with its export/check connection. The original input GMI was moved out of reach before reopening. Both custom slots exported byte-exactly from the restored bank; the edited per-channel sounds and global region/LFO values also matched. The original input file was then restored. The user's existing patch remained open and was returned to the foreground.

See `BANK_HOST_VALIDATION.json` for the tested binary hash and check results. This validates bank/file messages and saved-attribute restoration, including the tested global attributes. It does not constitute a new audio recording or a complete Inspector/attrui interaction test. The earlier 19-output audio recording remains the audio-host evidence below. Generated help/example patches pass JSON, connection-reference and vertical-bounds checks.

## 0.1.3 all-channel messages

The parser expands `ch 0` commands into a fully validated batch of direct channel edits. Broadcasts leave selected-channel routing unchanged. Nested `ch N op O parameter value` syntax works for both an individual channel and the broadcast address.

Regression checks cover six-channel TL and algorithm edits, independent playing pitches and MIDI velocity offsets, nested operator routing, broadcast gates/triggers/key masks, immediate configuration reads, preset saving, invalid commands, and whole-batch rejection when queue capacity is insufficient. PSG checks cover four-channel attenuation and three-tone frequency broadcasts. All three Release and all three UndefinedBehaviorSanitizer tests pass. Universal bundles pass signature verification; pinned native sources remain unchanged.

The MIDI example includes shared patch-edit messages. Generated patches pass JSON and connection-reference checks. Live Max verification of this addition remains pending.

## 0.1.2 YM MIDI notes

Both universal Max bundles build successfully. All three Release tests and all three UndefinedBehaviorSanitizer tests pass. MIDI checks cover all eight carrier masks, nearest pitch and fractional notes, atomic event parsing, native TL clamping, full velocity, repeated notes, stale and matching note-offs, algorithm changes, base-TL edits, raw register interactions, initialization, manual triggers, signal priority, signal disconnection, and configured preset saving. Invalid channel, pitch and velocity inputs are rejected.

A rendered PIANO1 comparison checks that velocity 64 produces approximately half the clean channel amplitude of velocity 127 (accepted RMS ratio 0.4–0.6). The 0.75 dB TL steps and chip arithmetic make this approximate. All pinned source files remain unchanged.

`examples/midi-notes.maxpat` provides six-voice MIDI allocation and clickable velocity messages. Generated patches pass JSON and connection-reference validation. Live Max playback of the new MIDI message and this example remains pending; the earlier host recording does not verify this addition.

## 0.1.1 global attributes

Both universal Max bundles build and pass signature verification. All three Release tests and all three UndefinedBehaviorSanitizer tests pass. New checks cover immediate configured-value reads before DSP, clamping, region-dependent timer aliases, raw-write synchronization, initialization, queued application to the audio engine, signal override versus stored attribute state, configured preset saving, and rejected batches leaving configuration unchanged.

The Max adapter keeps a control-only mirror using the existing encoder, protected on message threads. It does not advance chip time. This makes getters and preset saving immediately reflect accepted configuration while the audio engine remains owned by its callback. The audio callback does not access this mirror or its mutex.

Live Max `attrui` and patch save/reopen verification is pending; computer-use actions paused while the user edited Max. The earlier 19-output recording below verifies the previous audio implementation, not the new attribute interface.

After the host tests below, the project was renamed to `genmddj.soundchips`, including its folder, package metadata and internal C++ namespace. The renamed universal binaries were rebuilt and all three Release tests passed again. The recorded Max session predates these naming-only changes; audio processing and public object names are unchanged.

## Max host

Tested through the Max UI using computer use, on **Max 9.1.4 (6cc4519e5c9), Apple silicon, 48 kHz**. The patch recorded all 19 outputs to a 32-bit float WAV without connecting speakers.

The production object names loaded successfully. An initial test exposed a retrigger bug when a high gate signal was connected. This was fixed and covered by a regression that waits for the piano to decay before checking that a retrigger restores audible output. Since Max retains loaded native classes until restart, the final host run used the same final sources compiled with the development-only `.verify1` class-name suffix. This allowed a fresh load while leaving the user's other open patch intact. Shipped binaries use the agreed unsuffixed names. Restart Max before using them in that existing session.

The final recording contains **95,744 frames across all 19 channels**:

| Check | Result |
|---|---|
| All six YM channel stereo pairs | Nonzero, finite audio |
| YM mixed L/R | Nonzero, finite audio |
| PSG tones 1–3 and noise | Nonzero, finite audio |
| PSG mono mix vs four stems | Maximum float-file error 4.47e-8 |
| YM ladder mix vs clean stem sum | Maximum difference 0.032618; distinct as intended |
| YM left/right pairs with pan both | Identical |
| Invalid signals / rejected queue batches | Both zero in each object's Max Console report |
| Actual sample rate | Max `adstatus sr` and WAV header both 48,000 Hz |

[HOST_VALIDATION.json](HOST_VALIDATION.json) records channel RMS/peaks, recording hash and tested binary hashes. The validation waveform is retained in the source workspace at `build/host-smoke.wav`; it is not bundled in the install package. The development alias build is not shipped. Intel slices compile and pass bundle signature checks, but an Intel Max session was not exercised.

## Standalone tests

All three Release test executables passed, and all three also passed with UndefinedBehaviorSanitizer. The sanitizer log contains no runtime errors.

- Unchanged native YM2612 and PSG suites from the portable-player snapshot.
- Engine tests: audible/silent startup, output count and stem assignment, clean mix summation, both regions, exhaustive-code nearest-pitch comparisons, raw divider clock ownership, logical operator mapping, shared-register preservation, interleaved frequency latches, channel selection, channel-3 independent frequencies, mode inheritance, timers, DAC conversion endpoints, preset pitch recall, bounded batch rejection and invalid channel rejection.
- Connected-signal tests: scalar fallback, channel retargeting, exact divider fallback, held-gate retrigger after decay, constant noise-control signal preserving LFSR progression.
- Rendering tests at 44.1/48/96 kHz, multiple vector lengths, and a live PAL-to-NTSC switch. Changing vector partitioning produces identical samples for equivalent controls.

AddressSanitizer builds compiled but did not complete their runs in this environment (timeouts, including a `/bin/ps` permission diagnostic in the sandbox). Those runs are **not counted as passed**. The separate undefined-behavior run completed successfully.

## Fidelity boundary

Native chip source/header/table hashes match the handover checkpoint. The source manifest also verifies PIANO1, native tests, and copied reconstruction coefficients. The upstream ledger reports 797 YM and 1,066 PSG differential cases against external oracles. Those larger oracle matrices were not rerun for this Max package, and the oracle implementations are not included.

The wrapper preserves the pinned cores. The new causal host scheduler and 44.1 kHz reconstruction integration have local timing/summation tests and the Max recording above; they have not been claimed bit-identical to a complete portable-player song render. There is no analog motherboard-filter model, high-bandwidth direct-to-host renderer, pin-level bus timing, arbitrary custom clock, or hardware measurement comparison in this release.

## Reproduce from source

```sh
bash scripts/build_macos.sh
cmake -S . -B build-ubsan -DCMAKE_BUILD_TYPE=RelWithDebInfo -DENABLE_SANITIZERS=ON -DSANITIZERS=undefined -DCMAKE_OSX_ARCHITECTURES=arm64
cmake --build build-ubsan --parallel 4
ctest --test-dir build-ubsan --output-on-failure --timeout 30
```

For a fresh Max session, open `build/externals/host-smoke.maxpat`, enable DSP, click RUN, and then run `python3 scripts/check_host_recording.py`. Close speaker-connected patches or keep their outputs muted while testing. The test itself has no speaker connection. When rebuilding an already loaded external, restart Max or use a new development suffix and a correspondingly named test patch.

Package checks include universal `x86_64 arm64` executable slices, bundle metadata, ad-hoc signature validation, and valid JSON for help/example patchers. Binaries are locally signed rather than notarized.
