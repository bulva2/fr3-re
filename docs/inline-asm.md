# Inline assembly in fr3.exe

**Result: the only inline assembly the scan can prove is fpu.c's `fistp dword ptr [edi]` (0x40a070, 0x40a090), which
is already matched. None of the 5824 unfinished functions contains an instruction or sequence that needs asm.**
Asm made only of ordinary instructions can't be excluded (see "What the scan can't see").

| Confidence | Unfinished functions |
| --- | --- |
| certain | 0 |
| likely | 0 |
| unclear | 0 |

Rerun with `python tools/asmscan.py` (`--table` for the classification, an address for one annotated function). It
compiles the probes in `tools/asmscan_tests.c` with the project's flags, validates itself, then scans.

## Validation

- fpu.c's two functions are flagged; none of the other matching functions is, and none of the plain C or intrinsic probes.
- Ten probes with asm on purpose (`x_*`) are all flagged: `fistp` alone, `fistp` mixed with C casts, `frndint`, `fldcw`,
  `rdtsc`, `bswap`, `rep stosd`, `fsincos`, an `_asm` block using C locals, and a `modify` list naming an unused register.

## The earlier suspects

| Suspect | Verdict |
| --- | --- |
| 33 functions with `fistp` and no call just before it (0x429480, 0x4295f0, 0x4296b0, 0x42b980, 0x42bde0, 0x42cc60, 0x451670, 0x454e50, 0x458400, 0x4589c0, ...) | **Plain C casts.** The scheduler runs several `__CHP` calls first and the `fistp`s after them. Following the x87 stack, all 373 `fistp`s in unfinished functions store a value that went through `__CHP`. Plain C for 0x429480 compiled to the original's instruction sequence, apart from the register saves (the test was `__stdcall`). |
| 0x472700 (`fldln2`, `fyl2x`) | `log()` inlined twice (0x47279a, 0x4727d6): same bytes as probe `b_log`. |
| 0x504aa0 (`fldl2e`, `fprem`, `f2xm1`, `fscale`) | `exp()` inlined twice (0x504ee3, 0x505054): same 18 bytes as probe `b_exp`. |
| 0x4703f0, 0x4c0050, 0x512590, 0x525d10 | Bad entries: start inside an instruction. |
| 0x4be2b0, 0x4c04f0, 0x4c0520 | Bad entries: a jump table and float constants. |
| 0x4b3770 | A real function whose size in functions.csv is cut short by a jump table in its middle. No asm. |

## The helper

```c
void fpu_store_int(double value, int *result);
#pragma aux fpu_store_int = "fistp dword ptr [edi]" parm [8087] [edi] modify exact [8087];
```

**Tested:** compiling fpu.c gives the original's bytes for both functions (17 bytes each). It is the only helper found, so
there are no other proposals and no guesses. No unfinished function has it inline, so it doesn't need a shared header:
32 functions call `float_to_int` (0x40a070) instead, 103 times. Nothing calls `double_to_int` directly.

## Sequences checked

| Sequence | Finding |
| --- | --- |
| `fistp` without `__CHP` | Every C float-to-int cast calls `__CHP` (probes `a_fltint`, `a_fltint2`, `a_round`; OW `i87exp.c` `PrefixChop`). Casts to `unsigned __int64` call `__FDU87` instead. Only fpu.c breaks the rule. |
| `fnstsw ax` / `sahf` | Always a pair. |
| `fyl2x`, `fpatan`, `fptan`, `fprem`, `f2xm1`, `fscale` | Always with the companions their intrinsic emits. `atan2`, `pow`, `fmod`, `asin`, `acos`, `sinh`, `cosh` and `tanh` are calls to `IF@...`. |
| `repne movsd` + `and cl,3` + `repne movsb` | Always the whole `memcpy` pattern (the F2 prefix is Watcom's). `rep movsd` (F3) is a struct copy. |
| `[ebp+disp32]` where 8 bits are enough | What `_asm` emits for a C local. Never occurs, so no `_asm` block uses a local. |
| A register saved but never written, in a function without calls | What a too wide `modify` list leaves. Never occurs. |
| `shl reg, 1` | The compiler emits `add reg, reg`. Never occurs. |

## Class A: plain C

Evidence is the first matching function with the form (its source has no pragma aux) and/or the probe that compiles to it.
`setcc` and `jcc` stand for all conditions; `r8` includes `cl`, except as a shift count.

| Form | Matching | Unfinished | Evidence |
| --- | --- | --- | --- |
| `adc r32,r32` | 0 | 2 | probe a_i64 |
| `add m16,r16` | 1 | 0 | 0x404020 |
| `add m32,imm` | 5 | 6 | 0x404930 |
| `add m32,r32` | 14 | 61 | 0x401940 |
| `add r16,m16` | 1 | 0 | 0x403cd0 |
| `add r32,imm` | 556 | 4804 | 0x401010, probe a_int_mem |
| `add r32,m32` | 17 | 208 | 0x401660, probe d_and16 |
| `add r32,r32` | 341 | 2518 | 0x401190, probe a_int |
| `add r8,imm` | 0 | 4 | probe a_char |
| `add r8,r8` | 0 | 50 | probe a_char |
| `and m16,imm` | 1 | 0 | 0x430220 |
| `and m32,imm` | 0 | 1 | probe a_bits |
| `and m32,r32` | 0 | 19 | probe c_andmem |
| `and m8,imm` | 2 | 92 | 0x430220, probe a_bits |
| `and m8,r8` | 0 | 2 | probe a_char2 |
| `and r16,imm` | 0 | 16 | probe e_handle2 |
| `and r32,imm` | 148 | 1188 | 0x4012e0, probe a_int_mem |
| `and r32,m32` | 5 | 21 | 0x403430 |
| `and r32,r32` | 35 | 138 | 0x401190, probe a_int |
| `and r8,imm` | 71 | 377 | 0x4012e0, probe a_short |
| `and r8,r8` | 0 | 3 | probe a_char |
| `call imm` | 2296 | 25239 | 0x401030, probe a_i64 |
| `call m32` | 25 | 4716 | 0x401140 |
| `call r32` | 14 | 23 | 0x409e90, probe a_shortret |
| `cdq` | 4 | 6 | 0x40b0b0, probe b_abs |
| `cmp m16,imm` | 8 | 47 | 0x4048c0, probe a_shortcmp |
| `cmp m32,imm` | 220 | 1665 | 0x401030 |
| `cmp m8,imm` | 16 | 269 | 0x4050d0 |
| `cmp r16,imm` | 23 | 72 | 0x403100, probe a_shortcmp |
| `cmp r16,m16` | 6 | 5 | 0x403930 |
| `cmp r16,r16` | 0 | 4 | probe a_ushort |
| `cmp r32,imm` | 386 | 4342 | 0x401010, probe a_i64cmp |
| `cmp r32,m32` | 88 | 743 | 0x401030, probe c_idivm |
| `cmp r32,r32` | 225 | 1637 | 0x401660, probe a_shortcmp |
| `cmp r8,imm` | 88 | 111 | 0x4019b0, probe a_bits |
| `cmp r8,m8` | 13 | 31 | 0x401f60 |
| `cmp r8,r8` | 10 | 25 | 0x402c40, probe b_strchr |
| `cwde` | 0 | 8 | probe a_shortret |
| `dec m32` | 6 | 43 | 0x409470 |
| `dec m8` | 0 | 1 | probe c_incm8 |
| `dec r32` | 166 | 505 | 0x401590, probe a_int_mem |
| `dec r8` | 1 | 7 | 0x4315c0, probe a_char |
| `div m32` | 1 | 0 | 0x405e40 |
| `div r32` | 9 | 5 | 0x401bf0, probe a_uns |
| `fadd m32` | 19 | 2433 | 0x40de40, probe a_flt2 |
| `fadd m64` | 1 | 45 | 0x40b390, probe a_dbl |
| `fadd st(0)` | 0 | 2 | probe d_fadd0 |
| `fadd st(i)` | 1 | 210 | 0x430a50, probe a_flt2 |
| `fadd st(i),st(0)` | 0 | 4 | probe f_faddd |
| `faddp st(i)` | 5 | 392 | 0x40afb0, probe a_flt |
| `fchs` | 0 | 443 | probe a_flt |
| `fcomp m32` | 18 | 1482 | 0x40e380, probe a_fltcmp |
| `fcomp m64` | 0 | 121 | probe a_fltcmp |
| `fcomp st(i)` | 0 | 5 | probe d_fwrap |
| `fcompp` | 4 | 104 | 0x522760, probe a_fltcmp |
| `fdiv m32` | 5 | 257 | 0x40dc90, probe a_flt2 |
| `fdiv m64` | 0 | 1 | probe a_dbl |
| `fdiv st(i)` | 0 | 6 | probe a_flt |
| `fdivp st(i)` | 0 | 35 | probe a_flt2 |
| `fdivr m32` | 4 | 118 | 0x40e5b0 |
| `fdivr m64` | 0 | 3 | probe a_dbl |
| `fdivr st(i)` | 0 | 4 | probe a_flt |
| `fdivrp st(i)` | 5 | 139 | 0x40b010 |
| `fild m16` | 1 | 214 | 0x40e470, probe a_flt2 |
| `fild m32` | 32 | 913 | 0x40a580, probe a_flt2 |
| `fild m64` | 11 | 36 | 0x401660, probe a_flt2 |
| `fistp m32` | 14 | 356 | 0x40b0b0, probe a_fltint |
| `fistp m64` | 1 | 17 | 0x40b390, probe a_fltint |
| `fld m32` | 86 | 7798 | 0x40b0b0, probe a_flt |
| `fld m64` | 3 | 188 | 0x40afb0, probe a_dbl |
| `fld st(0)` | 9 | 255 | 0x40b390, probe a_flt |
| `fld st(i)` | 1 | 114 | 0x40b390, probe a_flt |
| `fld1` | 13 | 507 | 0x40b010, probe a_dbl |
| `fldz` | 8 | 613 | 0x4f7770, probe d_fwrap |
| `fmul m32` | 49 | 2963 | 0x401660, probe a_flt2 |
| `fmul m64` | 6 | 93 | 0x40a580, probe a_dbl |
| `fmul st(0)` | 0 | 58 | probe a_flt2 |
| `fmul st(0),st(0)` | 2 | 31 | 0x522560 |
| `fmul st(i)` | 4 | 996 | 0x40afb0, probe a_flt |
| `fmul st(i),st(0)` | 0 | 7 | probe f_fmuld |
| `fmulp st(i)` | 4 | 519 | 0x40afb0, probe a_flt |
| `fnstsw r16` | 22 | 1712 | 0x40e380, probe a_fltcmp |
| `fst m32` | 16 | 357 | 0x40e180, probe a_flt2 |
| `fst m64` | 1 | 15 | 0x40b0b0, probe a_round |
| `fst st(i)` | 0 | 29 | probe b_exp |
| `fstp m32` | 173 | 7779 | 0x40b0b0, probe a_flt2 |
| `fstp m64` | 10 | 231 | 0x401660, probe a_dbl |
| `fstp st(0)` | 1 | 86 | 0x40e180, probe b_tan |
| `fstp st(i)` | 4 | 123 | 0x40b390, probe b_exp |
| `fsub m32` | 10 | 1433 | 0x40e180, probe a_flt2 |
| `fsub st(i)` | 1 | 165 | 0x40e180, probe a_flt |
| `fsubp st(i)` | 2 | 65 | 0x40afb0, probe a_flt |
| `fsubr m32` | 3 | 229 | 0x40e180 |
| `fsubr st(i)` | 0 | 12 | probe a_flt |
| `fsubrp st(i)` | 1 | 145 | 0x40b390, probe a_flt2 |
| `fxch st(0),st(i)` | 22 | 5480 | 0x40afb0, probe a_flt |
| `idiv m32` | 0 | 5 | probe c_idivm |
| `idiv r32` | 13 | 70 | 0x40ae90, probe a_int |
| `imul r32,m32` | 1 | 18 | 0x403a60 |
| `imul r32,m32,imm` | 0 | 271 | probe e_rand |
| `imul r32,r32` | 3 | 220 | 0x4018c0, probe a_int |
| `imul r32,r32,imm` | 17 | 412 | 0x401500 |
| `inc m16` | 12 | 3 | 0x403100 |
| `inc m32` | 19 | 128 | 0x403100, probe b_enable |
| `inc m8` | 0 | 4 | probe c_incm8 |
| `inc r32` | 225 | 1858 | 0x4010c0, probe a_int_mem |
| `inc r8` | 0 | 5 | probe a_char |
| `jcc imm` | 2027 | 17727 | 0x401010, probe a_shortcmp |
| `jmp imm` | 535 | 5553 | 0x401030, probe a_char2 |
| `jmp m32` | 11 | 240 | 0x405e40, probe a_switch_dense |
| `lea r32,m32` | 1036 | 10672 | 0x401190, probe a_int |
| `mov m16,imm` | 21 | 66 | 0x402510 |
| `mov m16,r16` | 114 | 317 | 0x4012e0, probe a_int_mem |
| `mov m32,imm` | 368 | 3418 | 0x401890, probe a_i64mem |
| `mov m32,r32` | 1985 | 22405 | 0x401010, probe a_int_mem |
| `mov m8,imm` | 36 | 281 | 0x4019b0, probe a_char2 |
| `mov m8,r8` | 227 | 2349 | 0x401390, probe a_int_mem |
| `mov r16,m16` | 183 | 604 | 0x4012e0, probe a_int_mem |
| `mov r16,r16` | 15 | 33 | 0x403a60, probe a_ushort |
| `mov r32,imm` | 1430 | 18695 | 0x401030, probe a_uns |
| `mov r32,m32` | 3505 | 44067 | 0x401030, probe a_int_mem |
| `mov r32,r32` | 2515 | 20110 | 0x401030, probe a_int |
| `mov r8,imm` | 19 | 369 | 0x401b50, probe a_char2 |
| `mov r8,m8` | 407 | 2871 | 0x401390, probe a_int_mem |
| `mov r8,r8` | 93 | 410 | 0x4018c0, probe a_shift |
| `movsd m32,m32` | 40 | 1472 | 0x40b080, probe a_copy |
| `movsx r16,m8` | 0 | 16 | probe a_scharload |
| `movsx r32,m8` | 0 | 77 | probe a_scharload |
| `movsx r32,r16` | 1 | 4 | 0x523510, probe a_short |
| `movsx r32,r8` | 0 | 2 | probe a_scharload |
| `movzx r32,m8` | 2 | 27 | 0x4084e0, probe a_char2 |
| `movzx r32,r8` | 1 | 5 | 0x430fb0, probe a_char |
| `mul r8` | 0 | 10 | probe a_char |
| `neg r32` | 3 | 43 | 0x401190, probe a_abs |
| `neg r8` | 0 | 1 | probe a_char |
| `not r32` | 22 | 98 | 0x401db0, probe a_int |
| `not r8` | 1 | 2 | 0x405b10, probe a_char |
| `or m16,imm` | 0 | 1 | probe c_ormem1 |
| `or m16,r16` | 2 | 7 | 0x404140 |
| `or m32,imm` | 0 | 1 | probe f_allones |
| `or m32,r32` | 0 | 62 | probe a_bits |
| `or m8,imm` | 4 | 137 | 0x4012e0, probe a_bits |
| `or m8,r8` | 0 | 3 | probe a_char2 |
| `or r32,imm` | 2 | 19 | 0x401390, probe c_or32 |
| `or r32,m32` | 0 | 18 | probe d_or |
| `or r32,r32` | 73 | 234 | 0x4012e0, probe a_int |
| `or r8,imm` | 2 | 146 | 0x401390, probe a_int_mem |
| `or r8,r8` | 0 | 19 | probe a_char |
| `pop r32` | 2803 | 24722 | 0x401010, probe a_int |
| `push imm` | 524 | 7663 | 0x401030 |
| `push m32` | 62 | 2409 | 0x40e180 |
| `push r32` | 2326 | 21406 | 0x401010, probe a_int |
| `rep movsd m32,m32` | 2 | 30 | 0x4028b0, probe a_copy |
| `ret` | 1054 | 7795 | 0x401010, probe a_int |
| `ret imm` | 107 | 1100 | 0x401a70, probe a_shortcmp |
| `sahf` | 22 | 1712 | 0x40e380, probe a_fltcmp |
| `sar m32,imm` | 0 | 4 | probe a_shift_mem |
| `sar r32,cl` | 19 | 41 | 0x404140, probe a_shift |
| `sar r32,imm` | 73 | 476 | 0x402510, probe a_int |
| `sbb r32,imm` | 1 | 19 | 0x433720, probe a_i64mem |
| `sbb r32,r32` | 3 | 57 | 0x40b0b0, probe a_shift_mem |
| `setcc m8` | 0 | 3 | probe a_cmp |
| `setcc r8` | 22 | 205 | 0x402510, probe a_ushort |
| `shl r32,cl` | 65 | 68 | 0x401f60, probe a_shift |
| `shl r32,imm` | 137 | 2985 | 0x4012e0, probe a_imul |
| `shl r8,cl` | 0 | 4 | probe a_char |
| `shl r8,imm` | 0 | 25 | probe a_char |
| `shr m32,cl` | 0 | 16 | probe a_shift_mem |
| `shr m32,imm` | 1 | 0 | 0x402c40, probe a_shift_mem |
| `shr r16,imm` | 3 | 16 | 0x405a00 |
| `shr r32,cl` | 14 | 82 | 0x406570, probe a_shift |
| `shr r32,imm` | 135 | 410 | 0x401390, probe a_uns |
| `shr r8,imm` | 0 | 14 | probe a_char |
| `sub m32,imm` | 5 | 6 | 0x403a60 |
| `sub m32,r32` | 4 | 6 | 0x402490 |
| `sub r16,m16` | 1 | 0 | 0x403100 |
| `sub r32,imm` | 247 | 2783 | 0x4011f0, probe a_int_mem |
| `sub r32,m32` | 22 | 69 | 0x403a60 |
| `sub r32,r32` | 220 | 1457 | 0x401590, probe a_int |
| `sub r8,imm` | 2 | 2 | 0x403100, probe a_char2 |
| `sub r8,m8` | 0 | 1 | probe c_sub8 |
| `sub r8,r8` | 0 | 1 | probe a_char |
| `test m16,imm` | 0 | 3 | probe c_testm16 |
| `test m32,imm` | 2 | 66 | 0x40b0b0, probe a_fltcmp |
| `test m32,r32` | 5 | 28 | 0x4311d0 |
| `test m8,imm` | 14 | 460 | 0x401660, probe a_shortcmp |
| `test r16,imm` | 0 | 3 | probe a_shortcmp |
| `test r16,r16` | 10 | 17 | 0x403a60 |
| `test r32,imm` | 5 | 54 | 0x401500, probe c_testm16 |
| `test r32,r32` | 794 | 5684 | 0x401030, probe a_char2 |
| `test r8,imm` | 14 | 283 | 0x401740, probe a_bits |
| `test r8,r8` | 12 | 72 | 0x406310, probe a_copyloop |
| `xor m8,imm` | 0 | 4 | probe a_char2 |
| `xor r16,r16` | 1 | 81 | 0x51ea80 |
| `xor r32,r32` | 1039 | 11824 | 0x401010, probe a_int |
| `xor r8,imm` | 0 | 26 | probe a_int_mem |
| `xor r8,r8` | 14 | 212 | 0x4012e0, probe a_ushort |

## Class B: intrinsics

| Form | Matching | Unfinished | Caused by |
| --- | --- | --- | --- |
| `f2xm1` | 0 | 2 | `exp`; probe b_exp |
| `fabs` | 7 | 210 | `fabs`; probe a_round |
| `fcos` | 2 | 6 | `cos`; probe b_cos |
| `fldl2e` | 0 | 2 | `exp`; probe b_exp |
| `fldln2` | 0 | 2 | `log`; probe b_log |
| `fpatan` | 0 | 11 | `atan`; probe b_atan |
| `fprem` | 0 | 2 | `exp`; probe b_exp |
| `fptan` | 0 | 19 | `tan`; probe b_tan |
| `fscale` | 0 | 2 | `exp`; probe b_exp |
| `fsin` | 1 | 19 | `sin`; probe b_sin |
| `fsqrt` | 0 | 33 | `sqrt`; probe b_sqrt |
| `fyl2x` | 0 | 2 | `log`, `log10`; probe b_log |
| `repe cmpsb m8,m8` | 1 | 19 | `memcmp`; probe b_memcmp |
| `repne movsb m8,m8` | 61 | 142 | `memcpy`; probe b_memcpy |
| `repne movsd m32,m32` | 61 | 142 | `memcpy`; probe b_memcpy |
| `repne scasb r8,m8` | 29 | 86 | `strlen`, `strcat`, `memchr`; probe b_memchr |

Also intrinsics, but absent from the game's code: `fldlg2` (`log10`), `rol`/`ror` (`_rotl`, `_rotr`, `_lrotl`, `_lrotr`; plain C
rotates compile to two shifts and an `or`), `in`/`out` (`inp`, `outp`, ...), `cli`/`sti`/`cld` (`_disable`, `_enable`),
`jecxz` (`memchr`). `abs` gives `cdq; xor; sub`, all class A.

## Class C: asm only

None of these occurs in the unfinished functions. The reason comes from Open Watcom's generator (`3rdparty/ow-src/bld/cg`),
a later version than 11.0c, and no probe produced any of them. MMX, SSE, 3DNow! and `cmov` are class C too (no path).

| Instructions | Why |
| --- | --- |
| `fistp` of a value that skipped `__CHP` | see above; the only class C hit in the exe |
| `fldcw` | only inline rounding (a later Open Watcom switch) emits it |
| `fnstcw`, `fstcw` | as fldcw |
| `frndint` | G_FRNDINT exists in the tables, but nothing generates it |
| `fnclex`, `fninit`, `cpuid`, `bswap`, `xlatb`, `int`, `int3`, `lahf`, `xchg`, `loope`, `loopne`, `shld`, `shrd`, `bt`, `bts`, `btr`, `btc`, `bsf`, `bsr`, `lodsb`, `lodsd` | no path |
| `rdtsc` | only -et profiling |
| `wait` | no path at -fp5 |
| `pushfd`, `popfd` | only __interrupt/far call thunks |
| `pushal`, `popal` | only __interrupt/__saveregs |
| `loop` | no path at -5r |
| `stosb`, `stosd` | memset is a call |
| `rcl`, `rcr` | only pre-386 shifts |
| `emms` | MMX: no path |
| `prefetch`, `femms` | 3DNow!: no path |

## Unproven

Forms that occur in the game's code without evidence: None.

`fsincos` doesn't occur in it either, but isn't proven asm-only: OW's `i87opt.c` (`FSinCos`) can pair `sin(x)` and `cos(x)`.
11.0c didn't in the probes (`b_sincos`, `d_sincos`).

## What the scan can't see

- **Asm made only of ordinary instructions**, e.g. a `#pragma aux` with `fld`/`fmul`/`fstp` or integer arithmetic. Watcom's
  inline assembler encodes register moves and arithmetic the same way as the code generator, so the bytes don't help.
- **Asm that repeats an intrinsic**, e.g. a `fsqrt` helper instead of `sqrt()`.
- If a function resists matching and has a value in a fixed register for no visible reason, asm is still possible there.

## Bad entries in functions.csv

76 entries aren't functions. The scan skips them and covers their bytes through the code they belong to.

- Later blocks of a function (43): `413ec0`, `4291c0`, `429200`, `429210`, `429260`, `429280`, `4292a0`, `4292c0`, `429300`, `470500`, `47a060`, `47a070`, `485ab0`, `490070`, `4900f0`, `490100`, `490130`, `4a0020`, `4b1160`, `4b2290`, `4b3be0`, `4b4700`, `4b4740`, `4ba0b0`, `4ba160`, `4bbd40`, `4bbd60`, `4bbd80`, `4bbdb0`, `4bbe00`, `4bbe10`, `4c0060`, `4c3e20`, `4c8440`, `4cd1e0`, `4cd300`, `4cd320`, `512580`, `5125b0`, `5125d0`, `512620`, `512640`, `530130`
- Start inside an instruction (13): `4131d0`, `413ec2`, `4703f0`, `485ae0`, `490060`, `490120`, `4b2300`, `4ba0c0`, `4bbff0`, `4c0050`, `4cdf80`, `512590`, `525d10`
- Jump tables and constants (20): `43cc10`, `472180`, `491aa0`, `49d460`, `4abf70`, `4aea40`, `4aeff0`, `4af010`, `4af020`, `4af030`, `4af040`, `4af050`, `4af060`, `4be2b0`, `4c04f0`, `4c0520`, `4c0540`, `4c5bd0`, `4c5c00`, `52ea50`

32 pieces of code belong to no entry (mostly unreferenced or reached through a pointer). They were scanned too, without
hits: `4131c0-4131d5`, `435ab0-435ab4`, `435b00-435b04`, `435b10-435b14`, `4382c0-4382c4`, `444dc0-444dc8`, `4701a0-4701aa`, `4709c0-470f5f`, `472650-472658`, `473640-473644`, `476fa0-476fdf`, `4771b0-4771b6`, `47a440-47a4d7`, `47bed0-47bed5`, `4a0010-4a012b`, `4a4c80-4a4c85`, `4b3bd0-4b3bfd`, `4b3c00-4b3c0a`, `4b4730-4b4754`, `4b4760-4b4761`, `4bbfd0-4bbffd`, `4cd1c0-4cd25b`, `4cd2e0-4cd32a`, `4cdf90-4cdffa`, `4eada0-4eada5`, `512570-512597`, `5125a0-5125d1`, `512610-512641`, `512940-512944`, `525d00-525d14`, `525d20-525d55`, `52d400-52d407`
