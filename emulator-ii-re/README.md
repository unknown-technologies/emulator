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
  dump_tail_data.py         Inspects the non-code data appendix at the end of each image
exports/                  Checked-in Ghidra evidence JSON (regenerable, see below)
  fd/  hd/                  floppy OS, hard-disk OS
reversed/                 Where re-agent writes reconstructed .c files as the project grows
reports/                  re-agent's own output: per-function candidates, logs, knowledge graph
re-agent.yaml              auto-re-agent config for the floppy image (LLM provider, prompt rules, orchestrator bounds)
ghidra-bridge.yaml          Active ghidra-bridge target (see config/ for the hard-disk image's configs)
config/                   re-agent.hd.yaml / ghidra-bridge.hd.yaml -- the hard-disk image's configs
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
about their internal layout -- short version: the first 65536 bytes are
one flat Z80 address space (`address == file offset`, imported as a single
Ghidra program), and the trailing 7168 bytes are a non-code data appendix
(factory preset names + a lookup table), not something to disassemble.

**A previous version of this document described a different, wrong
2-segment split.** If something you read elsewhere (or in older commits)
mentions a `BOOT`/`MAIN` split or a `0x1C00` base-address shift, it's
describing that mistake -- see "What was wrong before" in
`docs/memory-map-hypothesis.md` for the full story and the evidence that
corrected it.

## Quick start

```bash
cd emulator-ii-re

# 1. One-time: download Ghidra + install ghidra-ai-bridge / auto-re-agent
./scripts/setup.sh

# 2. Import both images into Ghidra as 2 programs and auto-analyze them
./scripts/import_images.sh

# 3. Export Ghidra evidence to exports/ (already checked in, but this
#    regenerates it after any re-analysis)
./scripts/export_evidence.sh

# 4. Query evidence directly
source .venv/bin/activate
ghidra-bridge info
ghidra-bridge list
ghidra-bridge decompile ram:0fdb
ghidra-bridge strings preset

# 5. Run the reverser/checker loop on one function
re-agent reverse --address ram:0fdb

# ...or a small batch of not-yet-attempted, high-caller-count functions
./scripts/reverse_batch.sh fd 5
```

`re-agent reverse` shells out to an authenticated local `claude` CLI
(`llm.provider: claude-cli` in `re-agent.yaml`) by default -- no API key
needed if you already have Claude Code set up. Switch to `provider: claude`
+ `ANTHROPIC_API_KEY`, or `provider: openai` / `provider: codex`, to use a
different backend; see the `auto-re-agent` README for details.

To work against the hard-disk image instead of the default (floppy),
either pass `hd` to `scripts/reverse_batch.sh`, or copy the matching
configs over the active ones for direct `ghidra-bridge`/`re-agent` use:

```bash
cp config/ghidra-bridge.hd.yaml ghidra-bridge.yaml
re-agent --config config/re-agent.hd.yaml reverse --address ram:...
```

## Status

The memory-map hypothesis went through one significant correction early on
(see `docs/memory-map-hypothesis.md`) after cross-reference evidence showed
the original 2-segment split was wrong. Evidence and reversal results from
before that correction were discarded rather than left stale; what's
checked in now (`exports/fd`, `exports/hd`) reflects the corrected model.

43 functions found in the floppy image, 103 in the hard-disk image (see
`docs/findings.md` for caveats about comparing these two counts).
`scripts/reverse_batch.sh` and repeated `re-agent reverse --address ...`
calls are how to keep reversing them; `re-agent status` (per target
config) shows progress against each target's `re-agent-progress.*.json`.

Known weak points to shore up before trusting results at scale:
- What the `TAIL` data appendix's storage format is actually *for*, and
  how the OS code loads/addresses it, is unconfirmed
  (`docs/memory-map-hypothesis.md`).
- No structs/enums/globals were exported (0 each) -- Ghidra's raw-binary
  import doesn't infer types, so all data references currently show up as
  untyped `DAT_ram_XXXX`. Naming and typing memory-mapped I/O ports and
  RAM variables as they're identified would meaningfully improve later
  reversals' evidence quality.
- Whether the FD/HD function-count gap is a real code difference or an
  auto-analysis artifact hasn't been investigated.
