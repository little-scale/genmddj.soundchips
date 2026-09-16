# Factory instruments

The ordinary `.gmi` files in `presets/ym2612/factory` load in natural alphanumeric filename order. Use `preset 0 N` for all six voices or `preset C N` for one voice.

| Slot | Name |
|---|---|
| 0 | PIANO1 |
| 1 | PIANO2 |
| 2 | PIANO3 |
| 3 | CLAV |
| 4 | CRYSTAL1 |
| 5 | CRYSTAL2 |
| 6 | BRASS1 |
| 7 | BRASS2 |
| 8 | BRASS3 |
| 9 | HARPSICO |
| 10 | LEAD1 |
| 11 | LEAD2 |
| 12 | LEAD3 |
| 13 | MARIMBA |
| 14 | MARIMBA2 |
| 15 | MARIMBA3 |
| 16 | BASS1 |
| 17 | BASS2 |
| 18 | BASS3 |
| 19 | BASS4 |
| 20 | BASS5 |
| 21 | ORGAN1 |
| 22 | ORGAN2 |
| 23 | PLUCK1 |
| 24 | PLUCK2 |
| 25 | PLUCK3 |
| 26 | PLUCK4 |
| 27 | PLUCK6 |
| 28 | ROUNDED |
| 29 | SNARE |
| 30 | HAT |
| 31 | COWB |

Slots 32–255 start empty. `readbank` replaces the memory bank from a folder; `reloadbank` rereads it explicitly. Saved Max patches retain their embedded bank. Adding or renaming files can change slot numbers on the next folder load. `init` restores the startup sound but leaves bank edits intact.

Version 0.1.5 uses zero-based slots. Saved 0.1.4 banks migrate automatically; numeric messages need their preset argument reduced by one.
