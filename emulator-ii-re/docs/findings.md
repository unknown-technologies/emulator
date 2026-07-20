# Findings log

Running log of concrete, evidence-backed observations from the reversal
effort. Add to this as `re-agent` runs accumulate results -- prefer citing
addresses and quoting evidence over summarizing from memory.

**Note:** this log was rewritten after correcting a wrong memory-map
hypothesis (see `memory-map-hypothesis.md`, "What was wrong before").
Findings below are against the corrected model: one 65536-byte `RAM`
program per image, `address == file offset`.

## Image identity

- `EMUIIOS31.E2O` and `EMUIIOS31HD.E2O` are both exactly 72704 bytes, and
  differ in 28364 of those bytes (`cmp -l` byte count) -- substantially
  different code, not a trivial variant.
- The HD image contains the ASCII string `HardDisk 20 R3.1` at file offset
  `0x220`, referenced from code nearby. This lines up exactly with the
  filename (`EMUIIOS31HD` = Emulator II OS 3.1, hard-disk variant).

## Z80 vector table (both images, start of the `RAM` region)

Ghidra's default auto-analysis on the raw import (no manual hinting)
found the Z80's hardware-fixed restart vectors at their CPU-mandated
addresses: `RST0`@`0x00`, `RST1`@`0x08`, `NMI_ISR`@`0x66`, and similar.

## The `TAIL` data appendix (file offset `0x10000`-`0x11C00`, both images)

Not Z80 code -- see `memory-map-hypothesis.md`. Structure (floppy image):

- `+0x10000`: a 256-entry descending byte-ramp table (`00 FF FE FD FC ...`),
  repeated multiple times.
- `+0x1eb7b`-ish onward: a fixed-width, 32-byte-stride table of factory
  preset names, space-padded to 12 characters:
  ```
  Piano #1     Marcato Strg  Bass Synth 1  Elec Drum
  Cello Vln #1  Voices #1    Gong Tymp #1  Kalimba #1
  Bird Stream   Harp Arpeg   PompousChoir  Marimbas Low
  RMan Strat    Glass of H2O THX1138       HitSelection
  SALINASTRING  T8 816 JX3P  COPTERsteady  FAST JET-BYS
  COWS & BULL   HORSE EFX    WHALES        HARLEY STUFF
  CAR SOUNDS 1  HOT ROD      HORN SAMPLER  ...
  ```
  followed by many `Null Preset ` placeholder entries and zero padding.
  Regenerate this list with `scripts/dump_tail_data.py images/EMUIIOS31.E2O`.

This reads as the factory demo bank's preset table, bundled directly into
the OS distribution image.

## Strings found in the `RAM` code region itself (floppy image)

From `exports/fd/_strings.json` -- notably fewer than were found under the
old (wrong) split, because the preset-name table above turned out to live
entirely in `TAIL`, not `RAM`:

```
ram:3851  "NULL PRESET "
ram:42a6  "mabyted$"
ram:a2bc  "Seq Define [1-4]\r"
ram:a7f5  "Erase Prese"
ram:b739  "Macintosh"
ram:d0c5  "Continue?  [Y/N]"
```

## Note-name / variable-name strings (hard-disk image)

Found while tracking down the memory-map bug -- not from a formal export
pass, but worth recording:

```
file offset 0x2b44  "C C#D D#"           (note-name table)
file offset 0x411e  "dstlo", "blkhi"     (variable-name-shaped strings)
file offset 0xccc0  "16 Mac Interface"
file offset 0xccce  "17 Copy HD Sftwe"   (menu text, HD-specific)
```

## Function counts per imported program (corrected model)

From `exports/{fd,hd}/_index.json`:

| Program | Functions found |
|---|---|
| `EMUIIOS31.E2O` (floppy) | 43 |
| `EMUIIOS31HD.E2O` (hard-disk) | 103 |

Don't compare these to the old split's 83/13 -- that was counting
something else (a mis-based combination of real code and the `TAIL` data
appendix misread as code). Whether the FD/HD gap here is real or an
artifact of auto-analysis depth is an open question (see
`memory-map-hypothesis.md`).

## `auto-re-agent` reversal runs

- `FUN_ram_0ff0` (from the very first version of this project, before the
  memory-map bug was found): a successful pipeline proof-of-concept, but
  against a program whose addressing was wrong -- it doesn't correspond to
  a real firmware routine under the corrected map. Kept in mind as "the
  plumbing works," discarded as a real result.
- `FUN_ram_0fdb`/`FUN_ram_0fe4` under the old split: both failed
  (`UNKNOWN`/`FAIL` verdicts) after exhausting all review rounds, and the
  reverser's own commentary on `FUN_ram_0fdb` correctly identified the
  symptom of the real bug (jump targets it couldn't resolve into "a
  different, currently-unmapped ROM/RAM bank") without knowing the actual
  cause. That discrepancy is what triggered the investigation that found
  the memory-map bug in the first place.
- `FUN_ram_0fdb` re-run under the corrected map: see the next entry added
  once complete -- with cross-references now resolving inside the same
  program, this should decompile and reverse much more completely.

## Manually reviewed helper routines

The first small helper batch has been checked directly against the exported
assembly and recorded in `reversed/manual/confirmed_helpers.c`; detailed
address-by-address evidence is in `docs/manual-reversal-notes.md`.

- HD `ram:67e5` extracts the high nibble of `(HL)` and also decrements DE.
- HD `ram:2f3d` computes the eight-bit subtraction A minus B.
- FD `ram:2ec5` stores A through BC.
- HD `ram:2ef9` is a one-instruction `RET` stub.
- FD `ram:2ca5`/`ram:2caf` and HD `ram:2c74`, `ram:2cda`, `ram:51a9`,
  `ram:52ea`, `ram:5859`, `ram:6bfb`, and `ram:6c07` are small wrappers
  that load literal register arguments before calling or tail-jumping to a
  shared routine.
- HD `ram:7159` copies A to B and returns; Ghidra's `void (void)` signature
  hides that register output.

Names and C prototypes remain provisional because Ghidra reports an unknown
calling convention for the raw Z80 programs. The next high-value candidates
for deeper manual or `auto-re-agent` work are HD `ram:0ff0`, `ram:2b17`,
`ram:2c9b`, `ram:2cea`, and `ram:4433`, plus FD `ram:2a38` and `ram:2ed7`.
