# genmddj.gmi

A separate, non-audio Max 9 object for reading GENMDDJ FM `.gmi` files into editor controls. One message inlet, two message outlets, no arguments or signal connections required.

## Automatic preset bank

When each object is created (including reopening a patch), it loads the visible `.gmi` files directly beside `genmddj.gmi.mxo` into memory. Put them in the package's **externals folder**, alongside the external bundles, not inside the `.mxo` bundle. The package supplies the 32 factory GMI files there; slot 0 is PIANO1.

Files use case-insensitive natural alphanumeric filename order (`1`, `2`, `10`), numbered consecutively from **0**. Hidden files, subfolders and other extensions are ignored; `.GMI` is accepted. Up to 256 instruments are supported. Renaming, adding or removing files can change their indices on the next scan.

Startup loads the bank before patch loadbang messages arrive, but emits no parameter lists and selects no instrument. Send `preset 0` to populate controls with the first preset. Recall uses the in-memory copy; `reloadbank` rescans the same external folder. File changes do not affect recall until reload or object recreation. A reload leaves the last selected instrument available to `bang` until another recall/read.

An empty folder is allowed. A malformed file or more than 256 files rejects the whole scan; a failed reload preserves the previous bank and selected instrument. A failed startup scan leaves an empty bank, reports the error in the Console, and still permits `read` or a later `reloadbank`.

## Input

| Message | Behavior |
|---|---|
| `preset 0` | Recalls bank slot 0 and outputs its parameters. One integer index, 0–255; no channel argument. |
| `presetlist` | Lists bank indices, instrument names and source paths through the right outlet. |
| `reloadbank` | Reloads the GMI files beside this external and reports the count. Does not emit parameter lists. |
| `read` | Opens a file chooser. Cancellation retains the previous instrument. |
| `read "/full/path/instrument.gmi"` | Reads and validates one instrument, then outputs its parameters. Quote paths with spaces. Relative names use Max's search path. |
| `bang` | Outputs the last successfully loaded instrument without rereading the file. |

Files must be 72-byte `GMDJINS1` FM instruments with valid native parameter ranges. A failed read produces no parameter messages and retains the previous instrument. A bang before the first successful read or preset recall reports an error. Manual `read` does not alter the automatic bank. The reader does not embed its bank or selection in a saved patch: reopening scans the folder again, and a loadbang-connected `preset N` can restore the desired selection.

Read, preset, presetlist, reloadbank and bang run through Max's low-priority queue in received order. File access and dialogs do not run on the audio thread. Outputs arrive after the queued operation executes, not synchronously with its input message. The initial scan happens during object construction.

## Left outlet: tagged integer parameters

Channel parameters have one integer. Operator parameters have four integers in **OP1, OP2, OP3, OP4** order; the reader corrects GMI's stored OP1, OP3, OP2, OP4 order.

| Selector | Values | Range |
|---|---|---|
| `algorithm`, `feedback` | One each | 0–7 |
| `ams` | One | 0–3 |
| `fms` | One | 0–7 |
| `multiple` | Four | 0–15 |
| `detune` | Four | 0–7, native encoded values |
| `tl` | Four | 0–127, base TL before velocity |
| `ratescale` | Four | 0–3 |
| `attack`, `decay`, `sustainrate` | Four each | 0–31 |
| `release`, `sustainlevel` | Four each | 0–15 |
| `amenable` | Four | 0–1 |
| `ssg.hold`, `ssg.alternate`, `ssg.invert`, `ssg.enable` | Four each | 0–1, decoded per operator; all zero for older AM-only files |

For example, an OP2 byte of `A1` hex sets AM, SSG enable and alternate on OP2. Hold and invert are off. The reader sends every flag on each recall, so applying an older patch clears a previous patch's SSG-EG.

Pan is deliberately omitted. Tracker-only fields are not emitted. There is no conversion to normalized slider values or milliseconds. The reader does not know which YM channel or instance the patch controls.

## Right outlet: metadata and completion

A successful read or preset recall outputs `name <symbol>` and `path <symbol>`, then all 18 left-outlet parameter messages, then `status loaded`. A bang follows the same sequence but ends with `status repeated`. Names and paths containing spaces are single symbol arguments.

`presetlist` outputs `count N`, one `preset index name path` message per bank entry, then `status listed`. A successful `reloadbank` outputs `count N` and `status bankloaded`. The startup scan reports its count in the Console; use `presetlist` for an outlet-based query after patch connections exist.

On failure the right outlet emits `error <description>` followed by `status error`, and Max's Console also reports the error. Canceling the chooser emits only `status cancelled`. Use the final loaded/repeated status when downstream work needs all parameter messages to have arrived.

## Connect to multisliders

```text
genmddj.gmi
    |
route multiple detune tl ratescale attack decay sustainrate sustainlevel release
    |
prepend setlist
    |
multislider (4 sliders, integer mode, native range)
    |
ch 0 op 1 multiple $1, ch 0 op 2 multiple $2, ch 0 op 3 multiple $3, ch 0 op 4 multiple $4
    |
genmddj.ym2612~
```

Connect each route outlet to its matching control and parameter message. The `setlist` message updates a multislider without output, so reading a file can populate the interface silently. Manual slider edits still send their values. Bang a populated multislider to apply its displayed list. See the [Cycling '74 multislider reference](https://docs.cycling74.com/reference/multislider/) for these UI messages.

Open `examples/gmi-controls.maxpat` or `help/genmddj.gmi.maxhelp` for all fields wired to four-operator controls and scalar sliders. Click `preset 0` (or read a file), then click APPLY to send the displayed instrument to all six channels. APPLY becomes available after a successful load. Pan, pitch and gates remain independent. There is no speaker connection. The complete interface includes AM, AMS/FMS and SSG-EG controls so applying it matches a normal instrument recall. Applying a subset only edits that subset.

This object does not automatically load the instrument into a YM bank, create a note, or capture current YM edits. Its output describes the file. A later bang repeats that file's values rather than reading current slider or YM state.
