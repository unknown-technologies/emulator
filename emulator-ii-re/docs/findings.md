# Findings log

Running log of concrete, evidence-backed observations from the reversal
effort. Add to this as `re-agent` runs accumulate results -- prefer citing
addresses and quoting evidence over summarizing from memory.

## Image identity

- `EMUIIOS31.E2O` and `EMUIIOS31HD.E2O` are both exactly 72704 bytes, and
  differ in 28364 of those bytes (`cmp -l` byte count) -- substantially
  different code, not a trivial variant.
- The HD image's `BOOT` segment contains the ASCII string
  `HardDisk 20 R3.1` at file offset `0x220`, referenced from code near
  offset `0x22b` (a `CALL 0x2A38`-adjacent region). This lines up exactly
  with the filename (`EMUIIOS31HD` = Emulator II OS 3.1, hard-disk
  variant) and is good internal-consistency evidence for the `BOOT`
  segment's `0x0000` base (see `memory-map-hypothesis.md`).

## Z80 vector table (BOOT segments, both images)

Ghidra's default auto-analysis on the raw import (no manual hinting)
found the following at their CPU-mandated fixed addresses:

| Address | Floppy (`EMUIIOS31.E2O`) | Hard-disk (`EMUIIOS31HD.E2O`) |
|---|---|---|
| `0x00` | `RST0` | `RST0` |
| `0x08` | `RST1` | `RST1` |
| `0x10` | `RST2` | -- |
| `0x16` | `FUN_ram_0016` | `FUN_ram_0016` |
| `0x18` | -- | `RST3` |
| `0x20` | `RST4` | `RST4` |
| `0x66` | `NMI_ISR` | `NMI_ISR` |

## Factory preset / UI strings (MAIN segment, floppy image)

Recovered by `ghidra-bridge export strings` from `exports/main_fd/_strings.json`.
These read as genuine Emulator II factory content, not noise -- strong
evidence the `MAIN` segment's byte range and `0x0000` base are
approximately correct:

```
ram:1c51  "NULL PRESET "
ram:86bc  "Seq Define [1-4]\r"
ram:b4c5  "Continue?  [Y/N]"
ram:ef7b  "Piano #1    "
ram:ef9b  "Marcato Strg"
ram:efbb  "Bass Synth 1"
ram:efdb  "Elec Drum   "
ram:effb  "Cello Vln #1"
ram:f01b  "Voices #1   "
ram:f03b  "Gong Tymp #1"
ram:f05b  "Kalimba #1  "
ram:f07b  "Bird Stream "
ram:f09b  "Harp Arpeg  "
ram:f0bb  "PompousChoir"
ram:f0db  "Marimbas Low"
ram:f0fb  "RMan Strat  "
ram:f11b  "Glass of H2O"
ram:f15b  "HitSelection"
ram:f1bb  "COPTERsteady"
ram:f1db  "FAST JET-BYS"
ram:f1fb  "COWS & BULL "
ram:f21b  "HORSE EFX   "
ram:f23b  "WHALES      "
ram:f25b  "HARLEY STUFF"
ram:f27b  "CAR SOUNDS 1"
ram:f29b  "HOT ROD     "
ram:f2bb  "HORN SAMPLER"
ram:f33b  "GLASS SAMPLR"
ram:f35b  "SCREAM SMPLR"
ram:f37b..f51b  "Null Preset " (x14, a padded/empty preset-slot table)
```

These read as the factory demo bank's preset name table: 12-character,
space-padded fixed-width strings sitting in one contiguous run
(`0xef7b`-`0xf37b`, stride `0x20`), followed by a run of identical
`Null Preset ` placeholders -- exactly the shape of a fixed-size preset
name array indexed by preset slot number.

## Function counts per imported program

From `exports/*/​_index.json` after `scripts/export_evidence.sh`:

| Program | Segment | Functions found |
|---|---|---|
| `EMUIIOS31.E2O` | BOOT (floppy) | 10 |
| `EMUIIOS31HD.E2O` | BOOT (hard-disk) | 8 |
| `EMUIIOS31FD_main.bin` | MAIN (floppy) | 83 |
| `EMUIIOS31HD_main.bin` | MAIN (hard-disk) | 13 |

The HD `MAIN` count is suspiciously low relative to the floppy `MAIN`
count for what should be comparably-sized OS code -- see the open
questions in `memory-map-hypothesis.md`. Likely needs more analysis
seeding, not a sign the HD image is actually smaller/simpler.

## First `auto-re-agent` reversal run

`FUN_ram_0ff0` in the floppy `MAIN` segment (`exports/main_fd`) --
21 callers across the firmware, decompiled by Ghidra as a bare `void`
function. The reverser (Claude, via `claude-cli`) correctly identified it
as a single-instruction `RET` stub after reading the assembly evidence,
rather than inventing behavior to match its many call sites' apparent
argument-passing. Checker returned `PASS`, parity `green`. Full output in
`reports/re-agent/code/0x0ff0__FUN_ram_0ff0.cpp` and
`reports/re-agent-progress.example.json`.
