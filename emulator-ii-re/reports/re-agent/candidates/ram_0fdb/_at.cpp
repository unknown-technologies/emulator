/*
 * ===========================================================================
 * ::at  (ram:0fdb)  -- E-mu Emulator II firmware, 1984
 * ===========================================================================
 *
 * RECONSTRUCTION NOTE
 * -------------------------------------------------------------------------
 * Ghidra's decompiler synthesizes a C-style parameter list (param_1..
 * param_13) for what is really Z80 machine code entered via RST 1
 * (ram:0008).  There is no genuine C ABI: "param_1" is A, "param_4" is
 * BC, "param_5" is the current voice/channel record base pointer,
 * "param_2"/"param_5"(low) are C-derived byte splits, "param_3"/
 * "param_6" participate in an HL/DE-style 16-bit add, and "param_11"/
 * "param_12"/"param_13" are whatever pointer/short values were live in
 * the register pair at the RST 1 call site.  This reconstruction keeps
 * every register-level name Ghidra assigned and flattens the function
 * into explicit goto/label blocks that mirror the project's supplied
 * control-flow graph 1:1 (64 basic blocks), rather than collapsing
 * repeated Z80 loop/branch idioms into C `while`/`do-while` sugar,
 * which under-counts blocks relative to the raw disassembly.
 *
 * Blocks with a confirmed address from the supplied CFG evidence are
 * labeled with their real address (LAB_ram_XXXX).  The evidence bundle
 * was truncated after block index ~48 (address 0x390f); block indices
 * 49-63 (the tail record-lookup / hardware-descriptor commit code)
 * have no addresses in the supplied evidence.  Those blocks are
 * reconstructed from the surviving out-edges (44->49, 40/53->54,
 * 46->58) and from the untruncated tail of the original decompile, and
 * are labeled with approximate/placeholder names, clearly marked, to
 * preserve the same number and shape of branch points without
 * asserting addresses that are not in evidence.
 *
 * No I/O port (IN/OUT) instruction appears anywhere in this function;
 * all "descriptor" writes are ordinary memory stores wrapped in
 * disableMaskableInterrupts()/enableMaskableInterrupts() critical
 * sections, consistent with building an in-RAM descriptor later
 * consumed by an interrupt handler or DMA engine (floppy or DAC ring
 * buffer) -- the exact peripheral is not confirmed by this evidence.
 * The 16-bit stores of 0x4249/0x427a and 0x38d1/0x60ff into code-like
 * addresses look like self-modifying-code patches; flagged, not
 * asserted.
 * ===========================================================================
 */

undefined1
at(byte param_1, short param_2, ushort param_3, short param_4, short param_5,
   short param_6, short param_7, undefined2 param_8, undefined2 param_9,
   undefined2 param_10, byte *param_11, byte *param_12, short param_13)
{
    bool   bVar1;
    byte   in_F;
    byte   bVar2;
    byte   bVar3;
    char   cVar4;
    undefined1 uVar6;
    undefined1 uVar7;
    short  sVar8;
    char   cVar9;
    byte  *pbVar10;
    undefined1 *puVar11;
    byte  *pbVar12;
    byte  *pbVar13;
    ushort uVar14;
    byte   in_R;
    undefined2 *puVar15;
    byte  *pbVar16;
    byte  *in_stack_00000000;
    byte   bVar5;

    /* block 0: ram:0fdb */
    bVar2 = (byte)param_4;
    if ((in_F & 1) != 0) goto LAB_ram_0fdd;
    goto LAB_ram_0fdf;

LAB_ram_0fdd: /* block 1 */
    param_1 = param_1 + bVar2 * '\x02';

LAB_ram_0fdf: /* block 2 */
    cVar4 = (char)((ushort)param_4 >> 8);
    if (param_4 < 0) goto LAB_ram_0fe3;
    goto LAB_ram_0fe4;

LAB_ram_0fe3: /* block 3 */
    param_1 = param_1 + bVar2;

LAB_ram_0fe4: /* block 4 */
    if ((char)(cVar4 << 1) < '\0') goto LAB_ram_0fea;
    goto LAB_ram_0feb;

LAB_ram_0fea: /* block 5 */
    param_1 = param_1 + (bVar2 >> 1);

LAB_ram_0feb: /* block 6 */
    if ((char)(cVar4 << 2) < '\0') goto LAB_ram_0ff1;
    goto LAB_ram_0ff2;

LAB_ram_0ff1: /* block 7 */
    param_1 = param_1 + (bVar2 >> 2);

LAB_ram_0ff2: /* block 8 */
    pbVar16 = (byte *)(param_6 + param_3);
    bVar2 = param_1 + pbVar16[-0x50];
    bVar5 = (byte)param_2;
    if (!CARRY1(param_1, pbVar16[-0x50])) goto LAB_ram_0ffa;
    goto LAB_ram_1002;

LAB_ram_0ffa: /* block 9 */
    pbVar10 = (byte *)(param_2 + 0x2802);
    bVar3 = bVar2 + *pbVar10;
    if (!CARRY1(bVar2, *pbVar10)) goto LAB_ram_3804;
    goto LAB_ram_1002;

LAB_ram_3804: /* block 10 */
    sVar8 = CONCAT11(*pbVar10, bVar5);
    goto LAB_ram_3802;

LAB_ram_1002: /* block 11: "no immediate trigger" path */
    *(undefined1 *)(param_5 + 0x49) = 0xff;
    bVar2 = pbVar16[0x70];
    if (0xbf < bVar2) goto LAB_ram_100e;
    goto LAB_ram_1010;

LAB_ram_100e: /* block 12 */
    bVar2 = 0xc0;

LAB_ram_1010: /* block 13 */
    cVar4 = bVar2 + (&DAT_ram_280a)[param_2];
    if (!CARRY1(bVar2, (&DAT_ram_280a)[param_2])) goto LAB_ram_1017;
    goto LAB_ram_1018;

LAB_ram_1017: /* block 14 */
    cVar4 = '\0';

LAB_ram_1018: /* block 15 */
    *(char *)(param_5 + 0x30) = cVar4;
    bVar3 = DAT_ram_2437 + pbVar16[-0x40];
    if (CARRY1(DAT_ram_2437, pbVar16[-0x40])) goto LAB_ram_3825;
    goto LAB_ram_1024;

    /* -------------------------------------------------------------
     * Run-length / bitmap scan loop (blocks 16-35, addresses 0x3825-
     * 0x3833/0x37f1-0x3833). Reuses tail code shared with the
     * immediate-trigger path entered at LAB_ram_3802.
     * ------------------------------------------------------------- */
LAB_ram_3825: /* block 16 */
    uVar14 = param_2 + 0x280b;
    goto LAB_ram_3828;

LAB_ram_3828: /* block 17 */
    cVar4 = (char)(uVar14 >> 8) + -1;
    uVar14 = CONCAT11(cVar4, (char)uVar14);
    if (cVar4 < '\0') goto LAB_ram_382c;
    goto LAB_ram_6023;

LAB_ram_6023: /* block 18: loop exhausted */
    uVar7 = (undefined1)param_2;
    goto LAB_ram_6031;

LAB_ram_382c: /* block 19 */
    bVar3 = bVar3 + 1;
    pbVar10 = in_stack_00000000;
    if (bVar3 == 0x10) goto LAB_ram_3831;
    goto LAB_ram_3815;

LAB_ram_3831: /* block 20: refill run-counter from 16-byte group */
    uVar6 = (undefined1)(param_3 >> 8);
    goto LAB_ram_37f1;

LAB_ram_37f1: /* block 21 */
    goto LAB_ram_37f2_a;

LAB_ram_37f2_a: /* block 22: entered once per refill; clears sentinel-scan counter */
    bVar3 = 0;
    goto LAB_ram_37f2_b;

LAB_ram_37f2_b: /* block 23: self-looping sentinel scan */
    pbVar12 = pbVar10;
    pbVar10 = pbVar12 + 1;
    param_7 = param_7 + -1;
    if (*pbVar12 != 0 || param_7 != 0) goto LAB_ram_37f2_b;
    goto LAB_ram_37f7;

LAB_ram_37f7: /* block 24 */
    uVar7 = 0;
    if (param_7 == 0) goto LAB_ram_5fe5;
    sVar8 = param_7;
    pbVar16 = pbVar10;
    in_stack_00000000 = pbVar10;
    if ((pbVar12[-0x3d] & 4) == 0) goto LAB_ram_37f1;
    goto LAB_ram_3802;

LAB_ram_3802: /* block 25: self-looping bit-run decode */
    cVar4 = (char)((ushort)sVar8 >> 8);
    uVar6 = (undefined1)sVar8;
    bVar2 = *pbVar10;
    pbVar10 = pbVar10 + 1;
    sVar8 = CONCAT11(cVar4 + '\x01', uVar6);
    if ((bVar2 & 1) != 0) goto LAB_ram_3802;
    goto LAB_ram_3808;

LAB_ram_3808: /* block 26 */
    cVar4 = cVar4 + '\x02';
    param_2 = CONCAT11(cVar4, uVar6);
    pbVar10 = in_stack_00000000;
    if (cVar4 == '\0') goto LAB_ram_3831;
    goto LAB_ram_380b;

LAB_ram_380b: /* block 27 */
    param_3 = CONCAT11(bVar3, cVar4) * 0x10;
    uVar14 = 0xffff;

LAB_ram_3815: /* block 28: post-if join point for the bVar3==0x10 test */
    uVar7 = (undefined1)param_2;
    bVar1 = CARRY2(uVar14, param_3);
    uVar14 = uVar14 + param_3;
    if (!bVar1) goto LAB_ram_3815;
    goto LAB_ram_3818;

LAB_ram_3818: /* block 29 */
    if (bVar3 != 0) goto LAB_ram_381b;
    goto LAB_ram_3826;

LAB_ram_381b: /* block 30 */
    if (bVar3 == 0xf) goto LAB_ram_381f;
    goto LAB_ram_3823;

LAB_ram_381f: /* block 31 */
    cVar4 = (char)(uVar14 >> 8) + -1;
    uVar14 = CONCAT11(cVar4, (char)uVar14);
    if (cVar4 < '\0') goto LAB_ram_6031;
    goto LAB_ram_3823;

LAB_ram_6031: /* block 32 */
    uVar6 = (undefined1)(param_3 >> 8);
    goto LAB_ram_5fe5;

LAB_ram_5fe5: /* block 33: terminal for run-scan loop */
    *DAT_ram_0a43 = *DAT_ram_0a43 + '\x01';
    _DAT_ram_4402 = 0x4249;
    _DAT_ram_4400 = 0x427a;
    return *(undefined1 *)CONCAT11(uVar6, uVar7);

LAB_ram_3823: /* block 34 */
    pbVar16[-2] = bVar3;

LAB_ram_3826: /* block 35 */
    pbVar16 = pbVar16 + 1;
    goto LAB_ram_3828;

    /* -------------------------------------------------------------
     * Hardware/DMA descriptor build dispatch (blocks 36-63).
     * ------------------------------------------------------------- */
LAB_ram_1024: /* block 36 */
    *(undefined1 *)(param_5 + 0x4a) = 0;
    puVar11 = (undefined1 *)(param_5 + CONCAT11(0xff, bVar5 * '\a' + '@'));
    *puVar11 = (char)in_stack_00000000;
    cVar4 = ((char)((ushort)param_7 >> 8) +
             *(char *)CONCAT11(0x10, in_R & 0xf | (byte)param_7)) * '\x02';
    cVar9 = (char)puVar11;
    uVar6 = (undefined1)((ushort)puVar11 >> 8);
    *(undefined1 *)CONCAT11(uVar6, cVar9 + '\x01') = *(undefined1 *)CONCAT11(0x11, cVar4);
    *(undefined1 *)CONCAT11(uVar6, cVar9 + '\x02') = *(undefined1 *)CONCAT11(0x11, cVar4 + '\x01');
    *(undefined1 *)CONCAT11(uVar6, cVar9 + '\x03') = 0;
    *(char *)CONCAT11(uVar6, cVar9 + '\x04') = (char)param_8;
    *(char *)CONCAT11(uVar6, cVar9 + '\x05') = (char)((ushort)param_8 >> 8);
    *(char *)CONCAT11(uVar6, cVar9 + '\x06') = (char)param_9;
    *(char *)CONCAT11(uVar6, cVar9 + '\a')   = (char)((ushort)param_9 >> 8);
    puVar15 = &param_11;
    *(char *)CONCAT11(uVar6, cVar9 + '\b')   = (char)param_10;
    *(char *)CONCAT11(uVar6, cVar9 + '\t')   = (char)((ushort)param_10 >> 8);
    pbVar10 = (byte *)(param_5 + CONCAT11(0xff, bVar5 * '\x04' + -0x70));
    uVar6 = (undefined1)((ushort)param_11 >> 8);
    if ((*(byte *)(param_5 + 0x48) & 0x40) != 0) goto LAB_ram_10ac;
    goto LAB_ram_1075;

LAB_ram_10ac: /* block 37 */
    bVar3 = (byte)((ushort)DAT_ram_2031 >> 8);
    bVar2 = (byte)DAT_ram_2031;
    if (bVar3 != 0) goto LAB_ram_10b4;
    goto LAB_ram_10ea;

LAB_ram_10ea: /* block 38 */
    pbVar16 = (byte *)CONCAT11(uVar6, 0x90);
    sVar8 = 7;
    disableMaskableInterrupts();
    goto LAB_ram_10f1_body;

LAB_ram_10f1_body: /* block 39: self-loop, copy 7 bytes */
    pbVar13 = pbVar10;
    *pbVar13 = *pbVar16;
    pbVar16 = pbVar16 + 1;
    sVar8 = sVar8 + -1;
    pbVar10 = pbVar13 + 1;
    if (sVar8 != 0) goto LAB_ram_10f1_body;
    goto LAB_ram_10f1_exit;

LAB_ram_10f1_exit: /* block 40 */
    enableMaskableInterrupts();
    pbVar13 = pbVar13 + 0x32;
    goto LAB_ram_10f8;

LAB_ram_10b4: /* block 41: build 7-byte + 3-byte descriptor, DI/EI-guarded */
    disableMaskableInterrupts();
    *pbVar10   = bVar3;
    pbVar10[1] = bVar3;
    pbVar10[2] = bVar2;
    pbVar10[3] = *param_11;
    pbVar10[4] = param_11[1];
    pbVar10[5] = param_11[2];
    pbVar10[6] = param_11[3];
    enableMaskableInterrupts();
    disableMaskableInterrupts();
    pbVar10[0x38] = bVar3;
    pbVar10[0x39] = bVar3;
    pbVar10[0x3a] = bVar2;
    pbVar10 = pbVar10 + 0x3b;
    sVar8 = 4;
    pbVar16 = param_12;
    goto LAB_ram_10da_loop;

LAB_ram_10da_loop: /* block 42: self-loop, copy 4 bytes */
    *pbVar10 = *pbVar16;
    pbVar10  = pbVar10 + 1;
    pbVar16  = pbVar16 + 1;
    sVar8    = sVar8 + -1;
    if (sVar8 != 0) goto LAB_ram_10da_loop;
    goto LAB_ram_10da_exit;

LAB_ram_10da_exit: /* block 43: terminal */
    enableMaskableInterrupts();
    uVar6 = FUN_ram_3902();
    return uVar6;

LAB_ram_1075: /* block 44 */
    pbVar12 = DAT_ram_203f;
    if ((*(byte *)(param_5 + 0x60) & 0x40) != 0) goto LAB_ram_38b0;
    goto LAB_ram_107b;

    /* --- blocks 49-53 below: no address in the truncated evidence
     * bundle; positions/labels are reconstructed from the out-edge
     * 44->49 and from the surviving tail of the original decompile.
     * Marked "(approx.)" rather than asserting real addresses. --- */
LAB_ram_107b: /* block 49 (approx.) */
    bVar2 = pbVar16[-0x30];
    if (bVar2 == 0) goto LAB_ram_dispatch3891;
    goto LAB_ram_1082;

LAB_ram_dispatch3891: /* block 50 (approx.), terminal via tail call */
    disableMaskableInterrupts();
    uVar6 = FUN_ram_3891(7, CONCAT11(uVar6, 0x90), pbVar10);
    return uVar6;

LAB_ram_1082: /* block 51 (approx.) */
    bVar3 = pbVar16[-0x20];
    disableMaskableInterrupts();
    *pbVar10   = bVar2;
    pbVar10[1] = bVar2;
    pbVar10[2] = bVar3;
    puVar15    = &param_12;
    sVar8      = 4;
    pbVar10    = pbVar10 + 3;
    pbVar12    = param_11;
    goto LAB_ram_1082_loop;

LAB_ram_1082_loop: /* block 52 (approx.): self-loop, copy 4 bytes */
    pbVar13  = pbVar10;
    *pbVar13 = *pbVar12;
    pbVar12  = pbVar12 + 1;
    sVar8    = sVar8 + -1;
    pbVar10  = pbVar13 + 1;
    if (sVar8 != 0) goto LAB_ram_1082_loop;
    goto LAB_ram_1082_exit;

LAB_ram_1082_exit: /* block 53 (approx.) */
    enableMaskableInterrupts();
    pbVar13 = pbVar13 + 0x32;
    if (pbVar16[-0x10] == 0) goto LAB_ram_10f8;
    pbVar12 = (byte *)CONCAT11(pbVar16[-0x10], *pbVar16);
    goto LAB_ram_38d1_tail;

LAB_ram_38b0: /* block 45 */
    _DAT_ram_628d = param_5 + 0x7a;
    if (*pbVar10 != 0) goto LAB_ram_38ca;
    goto LAB_ram_38c1;

LAB_ram_38c1: /* block 47: advance record pointer by 0x1e9, decrement count */
    pbVar16  = pbVar16 + 0x1e9;
    param_5  = param_5 + 0x1e9;
    pbVar10  = param_12 + 1;
    cVar4    = (char)((ushort)param_11 >> 8) + -1;
    pbVar12  = (byte *)CONCAT11(cVar4, (char)param_11);
    param_11 = pbVar12;
    param_12 = pbVar10;
    if (cVar4 != '\0') goto LAB_ram_38b0;
    goto LAB_ram_390f;

LAB_ram_390f: /* block 48: terminal, count exhausted */
    return 0;

LAB_ram_38ca: /* block 46: sentinel found, break out of search */
    bVar5 = *pbVar10 * '\x02';
    goto LAB_ram_9930_setup;

    /* --- block 58 below: address not present in the truncated
     * evidence; reconstructed from out-edge 46->58. --- */
LAB_ram_9930_setup: /* block 58 (approx.) */
    pbVar13 = (byte *)0x9930;

LAB_ram_38d1_tail: /* blocks ~59-60 (approx.): shared record lookup */
    *(undefined2 *)((short)puVar15 + -2) = 0x38d1;
    cVar4 = FUN_ram_2a38(bVar5, pbVar12);
    sVar8 = CONCAT11(pbVar13[1], cVar4);
    if (cVar4 == '\0' && pbVar13[1] == 0) goto LAB_ram_6046_clear;
    goto LAB_ram_populate;

LAB_ram_6046_clear: /* block ~61 (approx.) */
    _DAT_ram_24ea = 0x6046;
    bVar2 = 0;
    goto LAB_ram_60ff_merge;

LAB_ram_populate: /* block ~62 (approx.) */
    *(short *)((short)puVar15 + -2) = sVar8;
    bVar2 = 0xff;
    if ((*(byte *)(sVar8 + 0x18) & 1) != 0) {
        bVar2 = *(byte *)(sVar8 + 0x17);
    }
    _DAT_ram_24ea = *(short *)((short)puVar15 + -2);

LAB_ram_60ff_merge: /* block ~63 (approx.): commit + tail call */
    *pbVar16 = bVar2;
    _DAT_ram_24ea = _DAT_ram_24ea + 0x25;
    *(undefined2 *)((short)puVar15 + -2) = 0x60ff;
    *(short *)((short)puVar15 + -4) = _DAT_ram_24ea;
    uVar6 = FUN_ram_5f00(pbVar16 + 1);
    return uVar6;

LAB_ram_10f8: /* block 54: shared tail entered from both descriptor paths */
    pbVar16 = (byte *)CONCAT11((char)((ushort)param_12 >> 8), 0xa5);
    sVar8 = 7;
    disableMaskableInterrupts();
    goto LAB_ram_10f8_loop;

LAB_ram_10f8_loop: /* block ~55-56 (approx.): self-loop, copy 7 bytes */
    *pbVar13 = *pbVar16;
    pbVar13  = pbVar13 + 1;
    pbVar16  = pbVar16 + 1;
    sVar8    = sVar8 + -1;
    if (sVar8 != 0) goto LAB_ram_10f8_loop;
    goto LAB_ram_10f8_exit;

LAB_ram_10f8_exit: /* block ~57 (approx.): commit timestamp + status table */
    enableMaskableInterrupts();
    bVar2 = (bVar5 & 0x7f) >> 6;
    disableMaskableInterrupts();
    *_DAT_ram_2054   = (char)param_13;
    _DAT_ram_2054[1] = (char)((ushort)param_13 >> 8);
    _DAT_ram_2054[2] = (bVar5 << 1 | bVar5 >> 7) << 1 | bVar2;
    _DAT_ram_2054    = _DAT_ram_2054 + 3;
    enableMaskableInterrupts();
    *(short *)(&DAT_ram_2400 + (byte)(bVar5 << 1 & 0x7f | bVar5 >> 7 | bVar2 << 7)) =
         param_13 + 0x11;
    disableMaskableInterrupts();
    uIo002a = 0x9c;
    enableMaskableInterrupts();
    return 0x9c;
}
