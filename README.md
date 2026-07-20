# E-mu emulator reverse engineering

Two related but independent projects analyzing E-mu sampler firmware:

- **[`emulator-ii-re/`](emulator-ii-re/)** -- reverse engineering the
  **Emulator II** OS firmware (two `.E2O` disk images) using Ghidra plus an
  LLM-driven reverser/checker pipeline
  ([`auto-re-agent`](https://github.com/Dryxio/auto-re-agent) /
  [`ghidra-ai-bridge`](https://github.com/Dryxio/ghidra-ai-bridge)) to
  produce evidence-backed candidate C reconstructions of its functions.
  Start here: [`emulator-ii-re/README.md`](emulator-ii-re/README.md).

- **[`emulator-i/`](emulator-i/)** -- a from-scratch software emulation of
  the earlier **Emulator I**'s digital logic, for offline analysis of that
  machine's firmware. Predates the Emulator II work above and uses a
  different approach (a hand-written Z80 + hardware emulator rather than
  Ghidra/LLM-driven reversal). See
  [`emulator-i/README.md`](emulator-i/README.md).

Both machines are Z80-based E-mu samplers from the early-to-mid 1980s;
`emulator-ii-re/docs/memory-map-hypothesis.md` leans on details documented
in `emulator-i/FLOPPY.md` (OS load conventions, banked-memory addressing)
as precedent when reasoning about the Emulator II's undocumented memory
layout.
