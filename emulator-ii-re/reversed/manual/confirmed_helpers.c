/*
 * Small Emulator II OS helpers reconstructed directly from the checked-in
 * Ghidra assembly exports.  These are behavioral descriptions, not a claim
 * that Ghidra recovered the original C prototypes.
 *
 * Z80 register inputs and outputs are represented as ordinary C parameters
 * and return values.  Names include the image and address until call-site
 * analysis supports stable semantic names.
 */

#include <stdint.h>

/* Provisional declarations for unresolved register-based dispatchers. */
extern void fd_ram_2ed7_dispatch(uint8_t a, uint16_t bc, uint16_t de);
extern void hd_ram_0fe7_dispatch(uint16_t iy);
extern void hd_ram_0fea_dispatch(uint16_t iy);
extern void hd_ram_2edf_dispatch(uint16_t hl, uint16_t de);
extern void hd_ram_2f0b_dispatch(uint8_t a, uint16_t bc, uint16_t de);
extern void hd_ram_5332_dispatch(uint8_t a, uint16_t hl);
extern void hd_ram_5930_dispatch(uint8_t l);

/* FD ram:2ca5: A=0, BC=0x003f, DE=0x547a, then tail-jump to ram:2ed7. */
void fd_ram_2ca5_dispatch_fixed_block(void)
{
    fd_ram_2ed7_dispatch(0, 0x003f, 0x547a);
}

/* FD ram:2caf: A=1, BC=0x000b, DE=0x5490, then tail-jump to ram:2ed7. */
void fd_ram_2caf_dispatch_fixed_block(void)
{
    fd_ram_2ed7_dispatch(1, 0x000b, 0x5490);
}

/* FD ram:2ec5: LD (BC),A; RET. */
void fd_ram_2ec5_store_byte(uint8_t *bc, uint8_t a)
{
    *bc = a;
}

/* HD ram:2c74: load IY with 0x54fd and call ram:0fe7. */
void hd_ram_2c74_dispatch_54fd(void)
{
    hd_ram_0fe7_dispatch(0x54fd);
}

/* HD ram:2cda: A=1, BC=0x000b, DE=0x54bb, then tail-jump to ram:2f0b. */
void hd_ram_2cda_dispatch_fixed_block(void)
{
    hd_ram_2f0b_dispatch(1, 0x000b, 0x54bb);
}

/* HD ram:2ef9: RET. */
void hd_ram_2ef9_noop(void)
{
}

/* HD ram:2f3d: the apparent LD H,H is a no-op; SUB B computes A-B. */
uint8_t hd_ram_2f3d_subtract_high_byte(uint8_t a, uint16_t bc)
{
    return (uint8_t)(a - (uint8_t)(bc >> 8));
}

/* HD ram:51a9: HL=0x76ec, DE=0x76b2, then tail-jump to ram:2edf. */
void hd_ram_51a9_dispatch_fixed_pair(void)
{
    hd_ram_2edf_dispatch(0x76ec, 0x76b2);
}

/* HD ram:52ea: two fixed-argument dispatches, the second a tail-jump. */
void hd_ram_52ea_dispatch_fixed_pair(void)
{
    hd_ram_0fea_dispatch(0x7a0c);
    hd_ram_5332_dispatch(0, 0x77f7);
}

/* HD ram:5859: dispatch the two literal L values in sequence. */
void hd_ram_5859_dispatch_literal_pair(void)
{
    hd_ram_5930_dispatch(0xaf);
    hd_ram_5930_dispatch(0xb6);
}

/*
 * HD ram:67e5: DEC DE is an observable register side effect; the returned A
 * is the high nibble of (HL).  The carry input to RRA does not survive the
 * final AND 0x0f.
 */
uint8_t hd_ram_67e5_extract_high_nibble(const uint8_t *hl, uint16_t *de)
{
    *de = (uint16_t)(*de - 1);
    return (uint8_t)(*hl >> 4);
}

/* HD ram:6bfb: DE=0x760b, HL=(0x76e9), then tail-jump to ram:2edf. */
void hd_ram_6bfb_dispatch_current(uint16_t value_at_76e9)
{
    hd_ram_2edf_dispatch(value_at_76e9, 0x760b);
}

/* HD ram:6c07: load IY with 0x8186 and call ram:0fe7. */
void hd_ram_6c07_dispatch_8186(void)
{
    hd_ram_0fe7_dispatch(0x8186);
}

/* HD ram:7159: LD B,A; RET, represented as the value returned in B. */
uint8_t hd_ram_7159_copy_a_to_b(uint8_t a)
{
    return a;
}
