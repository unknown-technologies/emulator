/*
 * FUN_ram_0ff0 - RET stub (0x0ff0)
 *
 * Single Z80 instruction: RET
 *
 * This is a trivial "no-op" leaf routine consisting solely of a return
 * instruction. It has no side effects, touches no registers, flags,
 * memory, or I/O ports, and performs no computation.
 *
 * It is called (unconditionally, CALL 0ff0h) from 21 distinct sites
 * throughout the firmware (e.g. FUN_ram_4553, FUN_ram_6b0b, FUN_ram_6fe0,
 * FUN_ram_2cea, FUN_ram_6bc7, FUN_ram_2a30, FUN_ram_3671, FUN_ram_6b7c,
 * FUN_ram_6e0f, FUN_ram_753e, and via thunk_FUN_ram_0ff0 at 0x2ec1).
 * This pattern is typical of:
 *   - a placeholder/stub for a feature not present in this firmware build
 *     (e.g. an unimplemented hardware option routine),
 *   - a patched-out call (original code replaced with a jump/call to a
 *     do-nothing routine during a firmware revision), or
 *   - a shared "no-op" target used by multiple call sites for conditional
 *     dispatch tables where the condition evaluates to "do nothing".
 *
 * No I/O ports are read or written. No flags or registers are modified
 * beyond the implicit stack pointer adjustment from RET (SP += 2).
 */

void FUN_ram_0ff0(void)
{
    /* Z80: RET
     * Pops return address off the stack and returns to caller.
     * No other observable effect. */
    return;
}
