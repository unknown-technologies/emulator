# Emulator II OS reverse engineering

Reverse engineering the E-mu Emulator II's OS firmware using
[Ghidra](https://ghidra-sre.org/) for binary analysis and
[`auto-re-agent`](https://github.com/Dryxio/auto-re-agent) /
[`ghidra-ai-bridge`](https://github.com/Dryxio/ghidra-ai-bridge) to drive an
LLM reverser/checker loop over the disassembly, producing candidate C
reconstructions of each function with cited evidence.

Unlike `auto-re-agent`'s original use case (filling in individual function
bodies in an existing, partially-reversed C++ project like `gta-reversed`,
validated by rebuilding it), there is no reference source for this
firmware at all -- we're originating the reconstruction from nothing but
the raw OS images. Build/test validation is therefore off
(`validation.enabled: false` in `re-agent.yaml`); the signal to trust is
the checker `PASS` + parity rating on each function, not a build.

See `../emulator-i/` for this repo's existing, unrelated Emulator I
digital-logic emulator (a different, earlier E-mu product).

## What's here

```
images/                   The two source OS images (see below)
docs/
  memory-map-hypothesis.md  How the images were mapped into Ghidra, and why -- read this first
  findings.md                Running log of concrete evidence as reversal progresses
scripts/
  setup.sh                 Downloads Ghidra 12.1.2 + installs the Python tooling
  import_images.sh         Imports both images into a headless Ghidra project, runs auto-analysis
  export_evidence.sh       Exports Ghidra evidence (decompile/xrefs/strings/pcode/cfg) to exports/
  reverse_batch.sh          Convenience loop: re-agent reverse over N not-yet-attempted functions
exports/                  Checked-in Ghidra evidence JSON (regenerable, see below)
  boot_fd/  boot_hd/  main_fd/  main_hd/
reversed/                 Where re-agent writes reconstructed .c files as the project grows
reports/                  re-agent's own output: per-function candidates, logs, knowledge graph
re-agent.yaml              auto-re-agent config (LLM provider, prompt rules, orchestrator bounds)
ghidra-bridge.yaml          Active ghidra-bridge target (see config/ for the other 3 programs)
config/                   Alternate ghidra-bridge.*.yaml files for the other 3 imported programs
```

`exports/` and `reports/` are checked in so you can start querying and
running `re-agent` immediately without installing Ghidra at all --
`ghidra-bridge`'s query commands (`decompile`, `xrefs-to`, `search`, ...)
just read the exported JSON. You only need Ghidra itself
(`scripts/setup.sh`) to redo the import/analysis/export steps, e.g. after
changing the memory-map hypothesis.

## The images

`EMUIIOS31.E2O` (floppy OS) and `EMUIIOS31HD.E2O` (hard-disk OS) are both
Emulator II operating system revision 3.1, 72704 bytes each. Read
`docs/memory-map-hypothesis.md` for what's actually known vs. assumed
about their internal layout -- short version: each is split into a 7168-byte
`BOOT` segment and a 65536-byte `MAIN` segment, both currently assumed to
be based at Z80 address `0x0000` independently, because the file is bigger
than the Z80's 64KB address space and can't be one flat load.

## Quick start

```bash
cd emulator-ii-re

# 1. One-time: download Ghidra + install ghidra-ai-bridge / auto-re-agent
./scripts/setup.sh

# 2. Import both images into Ghidra as 4 programs and auto-analyze them
./scripts/import_images.sh

# 3. Export Ghidra evidence to exports/ (already checked in, but this
#    regenerates it after any re-analysis)
./scripts/export_evidence.sh

# 4. Query evidence directly
source .venv/bin/activate
ghidra-bridge info
ghidra-bridge list
ghidra-bridge decompile 0x2a30
ghidra-bridge strings preset

# 5. Run the reverser/checker loop on one function
re-agent reverse --address 0x0ff0

# ...or a small batch of not-yet-attempted, high-caller-count functions
./scripts/reverse_batch.sh 5
```

`re-agent reverse` shells out to an authenticated local `claude` CLI
(`llm.provider: claude-cli` in `re-agent.yaml`) by default -- no API key
needed if you already have Claude Code set up. Switch to `provider: claude`
+ `ANTHROPIC_API_KEY`, or `provider: openai` / `provider: codex`, to use a
different backend; see the `auto-re-agent` README for details.

To work against the `BOOT` segment or the hard-disk image instead of the
default (`MAIN` segment, floppy image), copy the matching file from
`config/` over `ghidra-bridge.yaml`:

```bash
cp config/ghidra-bridge.boot_fd.yaml ghidra-bridge.yaml   # Z80 RST/NMI vector table, 10 functions
cp config/ghidra-bridge.boot_hd.yaml ghidra-bridge.yaml
cp config/ghidra-bridge.main_hd.yaml ghidra-bridge.yaml   # hard-disk OS, 13 functions found so far
```

## Status

One function (`FUN_ram_0ff0`) has been run through the full pipeline as a
proof that the setup works end-to-end -- see `docs/findings.md` and
`reports/re-agent/code/`. The other 82+ functions found in the floppy
`MAIN` image (plus whatever more thorough analysis turns up in the others)
are unreversed. `scripts/reverse_batch.sh` and repeated `re-agent reverse
--address ...` calls are how to keep going; `re-agent status` shows
progress against `re-agent-progress.json`.

Known weak points to shore up before trusting results at scale:
- The `BOOT`/`MAIN` split point (`0x1C00`) is inferred from byte-count
  arithmetic, not confirmed byte-by-byte (`docs/memory-map-hypothesis.md`).
- The hard-disk `MAIN` image only yielded 13 auto-discovered functions
  vs. the floppy image's 83; more Ghidra analysis (or manually seeding
  known-good entry points) will likely find more.
- No structs/enums/globals were exported (0 each) -- Ghidra's raw-binary
  import doesn't infer types, so all data references currently show up as
  untyped `DAT_ram_XXXX`. Naming and typing memory-mapped I/O ports and
  RAM variables as they're identified would meaningfully improve later
  reversals' evidence quality.
