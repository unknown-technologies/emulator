# Memory-map hypothesis (revised)

There is no official E-mu documentation for the Emulator II's OS memory
layout. Everything below is inferred from the image bytes themselves, from
publicly available reverse-engineering of the physical floppy format, and
(in an earlier, **wrong**, revision of this document) by flawed analogy
with the Emulator I firmware. This version corrects that mistake -- see
"What was wrong before" below if you're wondering why the repo history
shows a different split.

## What we're confident about

**CPU is Z80.** The independent "Disk layout of Emulator II floppy disks"
reverse-engineering document (by ///Esynthesist, based on oscilloscope
capture of the Emulator II's floppy controller bus) describes it as
"the Z80-based proprietary floppy disk controller... in the Emulator II."
Hand-disassembling the image bytes independently confirms this: dense,
sensible Z80 opcodes from byte 0 (`JR`, `LD IY,nn`, `CALL nn`, `LD A,(nn)`,
conditional `JR`, `IN`/`OUT`), with no garbage.

**`.E2O` = "Emulator II Operating system" file, by direct product-family
analogy.** E-mu used the equivalent `.E3O` extension for "Emulator III
operating system file" (documented on emxp.net, a site for E-mu disk
tooling). `EMUIIOS31.E2O` / `EMUIIOS31HD.E2O` read as "Emulator II OS
revision 3.1" / "...3.1, hard-disk variant" -- consistent with the
`HardDisk 20 R3.1` string found inside the HD image itself (see
`findings.md`).

**The image doesn't fit in one address space, but it isn't two
independent ones either.** Both files are exactly 72704 (`0x11C00`) bytes
-- bigger than the Z80's 64KB (`0x10000`) address space. It splits into
two pieces, but not the two pieces (and not the base addresses) an earlier
version of this document guessed.

## The current model

| Region | File bytes | Size | Base | What it is |
|---|---|---|---|---|
| `RAM` (imported as the whole Ghidra program) | `[0x0000, 0x10000)` | 65536 B | `0x0000`, i.e. **address == file offset** | The entire OS: boot code, the Z80 RST/NMI vector table at the bottom, and the bulk of the firmware's routines, all in one flat, contiguous address space. |
| `TAIL` (not imported into Ghidra -- it isn't code) | `[0x10000, 0x11C00)` | 7168 B | n/a | A data appendix: a 256-entry descending byte-ramp lookup table, followed by a fixed-width (32-byte stride) table of factory preset-name strings (`Piano #1`, `Marcato Strg`, ...), followed by zero padding. Inspect it with `scripts/dump_tail_data.py images/EMUIIOS31.E2O`. |

`scripts/import_images.sh` imports only the `RAM` region as a Ghidra
program (one per image: `EMUIIOS31.E2O`, `EMUIIOS31HD.E2O`), with
`address == file offset` directly -- no shift, no split point to get
wrong.

## Evidence

Ghidra's default auto-analysis, run *blind* (no hints beyond "Z80, base
0"), found the Z80's hardware-fixed restart vectors sitting at exactly
their CPU-mandated offsets: `RST0`@`0x00`, `RST1`@`0x08`, `NMI_ISR`@`0x66`,
etc. RST/NMI vector addresses are fixed by the Z80 silicon, not software
convention, so finding coherent decoded code at exactly those offsets is
strong evidence `base = 0x0000` is right for the start of the file.

The decisive evidence, though, is **cross-reference resolution**. Code
near the start of the file (file offset `~0x0fdb`, well inside what an
earlier hypothesis called a separate 7168-byte "boot" region) contains
fixed jump/call targets like `0x3804`, `0x3825`, `0x3891`, `0x38b0`,
`0x38ce`, `0x3902` -- addresses *outside* that earlier hypothesis's
7168-byte boot region. Reading those same offsets directly out of the raw
file (not through any Ghidra import) lands on unmistakably real content:

```
file offset 0x3850: "NULL PRESET "
file offset 0x3891: "OT FOUND" (mid-string, "...NOT FOUND...")
file offset 0x2b44 (from the HD image): "C C#D D#" (a note-name table)
file offset 0x411e (HD image): "dstlo", "blkhi" (variable-name-shaped strings)
file offset 0xccc0 (HD image): "16 Mac Interface", "17 Copy HD Sftwe[re]" (menu text)
```

A jump target that, read as a **raw file offset with no adjustment**,
lands on exactly the right string or code is conclusive: the firmware's
real addresses equal file offsets directly, for the whole first 65536
bytes. There's no independent "boot" region requiring its own base address
-- it was never a separate address space in the first place.

## What was wrong before

An earlier version of this document split the image into a 7168-byte
"BOOT" segment (file bytes `[0x0000, 0x1C00)`) and a 65536-byte "MAIN"
segment (file bytes `[0x1C00, 0x11C00)`), **both independently based at
`0x0000`**. That second `0x0000` base was the bug: it applied a spurious
`-0x1C00` shift to every address in the larger segment.

That hypothesis wasn't unfounded -- it was built on real analogy (Emulator
I's OS is documented as "2 tracks" loaded to a fixed address,
`emulator-i/FLOPPY.md`) and seemed to check out on its own terms: Ghidra
found a plausible-looking RST/NMI vector table at address `0x0000` in
*both* segments, and decompiling "MAIN" recovered readable preset-name
strings. In hindsight, both of those were **artifacts of the mistake, not
evidence for it**: Ghidra's Z80 support names functions at addresses
`0x00`/`0x08`/etc. `RSTn` by convention regardless of the actual opcodes
there, so finding "RST0" in a program I had personally rebased to start at
0 didn't independently confirm anything. And a plain-text string scan
finds strings wherever they physically are in the file -- it doesn't care
what address label a given import scheme assigned them, so "the strings
are readable" didn't validate the *address split*, only that Ghidra could
extract text at all.

The bug surfaced once function bodies from the "BOOT" segment referenced
absolute addresses that didn't resolve inside their own segment (visible
as `Could not follow disassembly flow into non-existing memory` warnings
during `ghidra-bridge export`, and as an LLM reversal of `FUN_ram_0fdb`
that correctly flagged its own jump targets as landing in "a different,
currently-unmapped ROM/RAM bank" -- a symptom of the real bug, reported
honestly rather than papered over). Manually checking those target
addresses as raw file offsets (instead of through either segment's
Ghidra-assigned addressing) is what turned up the strings above and
settled it.

Net effect: the two early "boot_fd"/"boot_hd" Ghidra programs and the
`FUN_ram_0fdb`/`FUN_ram_0fe4` reversal attempts against them were
discarded (see git history if you want to see what they looked like) --
their addresses didn't mean what the writeup at the time claimed. The
`0x0ff0` demo function from the very first version of this project was
also against the mis-based "MAIN" program and doesn't correspond to
anything meaningful under the corrected map; treat it as a (successful)
proof that the *pipeline mechanics* work, not as a real piece of reversed
firmware.

## What is genuinely NOT confirmed -- natural next steps

1. **What the `TAIL` data appendix is *for*.** It's clearly preset/patch
   data (names + what's probably an envelope or amplitude ramp table), but
   nothing yet explains how the `RAM` code addresses/loads it (floppy
   sector reads with their own addressing? A separate bank-select I/O
   port? Something else?). `scripts/dump_tail_data.py` is a starting point,
   not an answer.
2. **Whether the FD and HD images' function-count difference (43 vs. 103)
   reflects real code differences or just how much Ghidra's default
   auto-analysis managed to find without more seeding.** Given the HD
   image now has *more* discovered functions, this needs re-examining
   fresh -- don't reuse conclusions from the old (wrong) split's 83-vs-13
   numbers, which were measuring something else entirely.
3. **I/O port semantics.** Ports like `0x2A` (see `findings.md`) are read
   and written from multiple places but their hardware identity (floppy
   controller vs. DAC vs. front panel vs. MIDI UART) isn't confirmed.

If you find evidence that changes this picture again, update
`scripts/import_images.sh`, re-run it plus `scripts/export_evidence.sh`,
and correct this document rather than leaving stale claims in place --
that's exactly the mistake this revision is fixing.
