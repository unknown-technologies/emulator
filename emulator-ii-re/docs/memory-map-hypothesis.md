# Memory-map hypothesis (unverified, falsifiable)

There is no official E-mu documentation for the Emulator II's OS memory
layout. Everything below is inferred from the image bytes themselves, from
publicly available reverse-engineering of the physical floppy format, and
by analogy with the Emulator I firmware already documented in this
repository (`../emulator-i/FLOPPY.md`). Treat it as a working hypothesis to
be corrected as the reversal progresses, not as fact.

## What we're fairly confident about

**CPU is Z80.** The independent "Disk layout of Emulator II floppy disks"
reverse-engineering document (by ///Esynthesist, based on oscilloscope
capture of the Emulator II's floppy controller bus) describes it as
"the Z80-based proprietary floppy disk controller... in the Emulator II."
Hand-disassembling the first ~950 bytes of both `.E2O` files independently
confirms this: dense, sensible Z80 opcodes from byte 0 (`JR`, `LD IY,nn`,
`CALL nn`, `LD A,(nn)`, conditional `JR`, `IN`/`OUT`), with no garbage.

**`.E2O` = "Emulator II Operating system" file, by direct product-family
analogy.** E-mu used the equivalent `.E3O` extension for "Emulator III
operating system file" (documented on emxp.net, a site for E-mu disk
tooling). `EMUIIOS31.E2O` / `EMUIIOS31HD.E2O` read as "Emulator II OS
revision 3.1" / "...3.1, hard-disk variant" -- consistent with the
`HardDisk 20 R3.1` string found inside the HD image itself (see
`findings.md`).

**The image can't be one flat load.** Both files are exactly 72704
(`0x11C00`) bytes -- bigger than the Z80's 64KB (`0x10000`) address space.
Something has to give: either the file packs more than one addressable
region, or addresses wrap/bank in a way not yet understood.

## The working hypothesis

72704 = 7168 + 65536, exactly:

| Segment | File bytes | Size | Hypothesized base | Rationale |
|---|---|---|---|---|
| `BOOT` | `[0x0000, 0x1C00)` | 7168 B (2 × 3584-byte tracks) | `0x0000` | Matches Emulator I's own documented convention: "2 tracks 'operating system'" loaded by the boot ROM to a fixed low address (`emulator-i/FLOPPY.md`). 3584 B/track also matches the *physical* EII floppy sector size documented for library/performance disks. |
| `MAIN` | `[0x1C00, 0x11C00)` | 65536 B (one full bank) | `0x0000` | The remainder is exactly one full 64KB Z80 address space -- plausible as a complete RAM/bank snapshot rather than a partial load. |

`scripts/import_images.sh` encodes this split, producing 4 Ghidra programs
(`EMUIIOS31.E2O`, `EMUIIOS31HD.E2O` = `BOOT`; `EMUIIOS31FD_main.bin`,
`EMUIIOS31HD_main.bin` = `MAIN`), each based at `0x0000` independently
rather than one continuous `0x0000`-`0x11C00` range.

## Evidence that increased confidence in this specific split

Ghidra's default auto-analysis, run *blind* (no hints beyond "Z80, base
0"), found the Z80's hardware-fixed restart vectors sitting at exactly
their CPU-mandated offsets in **both segments independently**:

- `RST0`@`0x00`, `RST1`@`0x08`, `RST2`@`0x10`, `RST4`@`0x20`, `NMI_ISR`@`0x66`
  in the `BOOT` segments
- `RST0`@`0x00`, `RST1`@`0x08`, `RST5`@`0x28`, `NMI_ISR`@`0x66` in the
  floppy `MAIN` segment; a similar set in the HD `MAIN` segment

RST/NMI vector addresses are fixed by the Z80 silicon, not software
convention, so finding coherent decoded code sitting at exactly those
offsets by chance -- in two independently-guessed segments -- is unlikely.
It's reasonable evidence that `base = 0x0000` is right for both, even
though it doesn't confirm the *split point* is exactly `0x1C00`.

Separately, decompiling the floppy `MAIN` segment recovered readable
strings that are recognizably real Emulator II content -- factory preset
names (`Piano #1`, `Marcato Strg`, `Bass Synth 1`, `Elec Drum`,
`Cello Vln #1`, `Kalimba #1`, `PompousChoir`, ...) and UI text
(`NULL PRESET`, `Continue?  [Y/N]`, `Seq Define [1-4]`) -- see
`findings.md` for the full list. Garbage code/data alignment doesn't
typically decode into semantically coherent factory content, so this is
independent, content-level corroboration that the `MAIN` segment's byte
range and base address are at least approximately right.

## What is genuinely NOT confirmed -- natural next steps

1. **The exact split offset (`0x1C00`).** It's inferred purely from
   byte-count arithmetic (72704 = 7168 + 65536) plus the Emulator I
   2-track analogy. Nobody has checked, byte-by-byte, that code flow
   actually stops making sense at `0x1C00` in one interpretation and
   starts making sense at `0x0000` in the other. A wrong split would
   misalign a function that actually straddles the boundary.
2. **Whether `BOOT` and `MAIN` are truly two independently based
   `0x0000` regions**, as opposed to (for example) one being a banked
   page swapped in over the other via an I/O port, or `BOOT` being
   ROM-resident code that's only *mapped* at `0x0000` transiently during
   the earliest boot stage before RAM/banking takes over.
3. **The FD-vs-HD `MAIN` function-count gap (83 vs. 13).** This almost
   certainly reflects Ghidra's default auto-analysis finding fewer
   entry points to seed from in the HD image, not a real difference in
   code density between the two OS variants. More analysis (call-target
   propagation, function-start pattern search, or manually seeding
   known-good addresses from the FD image) should close most of this
   gap before drawing conclusions from it.

If you find evidence that changes this picture, update the split
constants in `scripts/import_images.sh`, re-run
`scripts/import_images.sh` + `scripts/export_evidence.sh`, and correct
this document rather than leaving two contradictory sources of truth.
