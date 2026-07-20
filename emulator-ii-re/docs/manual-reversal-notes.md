# Manual reversal notes

This log records small routines that were manually checked against the
assembly in `exports/{fd,hd}/ram_*.json`. The corresponding behavioral C is
in `reversed/manual/confirmed_helpers.c`.

The names are intentionally provisional. Ghidra reports `unknown` calling
conventions and mostly `undefined ... (void)` signatures for these raw Z80
images, so the C arguments model register values rather than recovered source
prototypes. A tail `JP` is written as a C call because the distinction does not
change the helper's observable intent, but it remains noted below.

| Image/address | Provisional name | Evidence-backed behavior |
|---|---|---|
| FD `ram:2ca5` | `fd_ram_2ca5_dispatch_fixed_block` | Loads A=`0`, BC=`0x003f`, DE=`0x547a`; tail-jumps to `ram:2ed7`. |
| FD `ram:2caf` | `fd_ram_2caf_dispatch_fixed_block` | Loads A=`1`, BC=`0x000b`, DE=`0x5490`; tail-jumps to `ram:2ed7`. |
| FD `ram:2ec5` | `fd_ram_2ec5_store_byte` | `LD (BC),A; RET`: stores one byte through BC. |
| HD `ram:2c74` | `hd_ram_2c74_dispatch_54fd` | Loads IY=`0x54fd`; calls `ram:0fe7`. |
| HD `ram:2cda` | `hd_ram_2cda_dispatch_fixed_block` | Loads A=`1`, BC=`0x000b`, DE=`0x54bb`; tail-jumps to `ram:2f0b`. |
| HD `ram:2ef9` | `hd_ram_2ef9_noop` | A single `RET`; no register or memory change is visible in the routine. |
| HD `ram:2f3d` | `hd_ram_2f3d_subtract_high_byte` | `LD H,H; SUB B; RET`: returns A minus the high byte of BC modulo 256; flags are not modeled. |
| HD `ram:51a9` | `hd_ram_51a9_dispatch_fixed_pair` | Loads HL=`0x76ec`, DE=`0x76b2`; tail-jumps to `ram:2edf`. |
| HD `ram:52ea` | `hd_ram_52ea_dispatch_fixed_pair` | Calls `ram:0fea` with IY=`0x7a0c`, then tail-dispatches to `ram:5332` with A=`0`, HL=`0x77f7`. |
| HD `ram:5859` | `hd_ram_5859_dispatch_literal_pair` | Calls `ram:5930` with L=`0xaf`, then tail-jumps there with L=`0xb6`. |
| HD `ram:67e5` | `hd_ram_67e5_extract_high_nibble` | Decrements DE, loads A from `(HL)`, rotates right four times, masks with `0x0f`; the result is `(HL) >> 4`. |
| HD `ram:6bfb` | `hd_ram_6bfb_dispatch_current` | Loads DE=`0x760b`, HL from word `0x76e9`; tail-jumps to `ram:2edf`. |
| HD `ram:6c07` | `hd_ram_6c07_dispatch_8186` | Loads IY=`0x8186`; calls `ram:0fe7`. |
| HD `ram:7159` | `hd_ram_7159_copy_a_to_b` | `LD B,A; RET`: copies the incoming A register to B. |

## Caveats

- The dispatcher declarations in the C file are register-shaped placeholders,
  not confirmed source-level prototypes.
- `ram:2edf`, FD `ram:2ed7`, HD `ram:0fe7`, HD `ram:0fea`, HD `ram:2f0b`,
  HD `ram:5332`, and HD `ram:5930` still need semantic names.
- The four `RRA` operations at HD `ram:67e7` consume carry, but the injected
  carry bits land above bit 3 and are discarded by `AND 0x0f`; the low nibble
  is therefore exactly the original high nibble.
- Flags changed by helpers such as `SUB B` are not represented in the current C
  layer. Revisit their interfaces if callers prove those flags are consumed.

## Next manual targets

The highest-value unresolved candidates from the current catalog are HD
`ram:0ff0`, `ram:2b17`, `ram:2c9b`, `ram:2cea`, and `ram:4433`, plus FD
`ram:2a38` and `ram:2ed7`. Their current decompiler output or control-flow
boundaries need more scrutiny than the helpers above.
