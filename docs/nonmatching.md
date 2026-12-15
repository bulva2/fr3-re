# Open differences

Every function must end byte-identical. This lists the ones that don't yet, with what has been ruled out, so nobody
repeats it.

## `huft_build` (0x407400, zlib inftrees.c): stack layout

Instructions are identical; only stack offsets differ. The original puts `c[]` at the bottom of the frame
(ebp-0x120) with `x[]` 0x40 above it; ours has `x[]` at the bottom and `c[]` above, and the spill slots of the
parameters shift too. Ruled out: local declaration order (swaps and reversals of c/x/u/r), renaming locals, every
`-o` letter, `-of`/`-zu` on/off, zlib 1.1.4's inftrees.c. FR2's debug info shows stock 1.1.3 declarations and
struct layouts. Open Watcom 1.1-1.3 change it (worse); 11.0c and OW 1.0 agree.

## `huft_build` under `-zw` (current state)

`-zw` fixed the array/scalar slots (1170 -> 28 bytes). `z = (int)z > l ? l : z;` fixed the one code difference:
the original compares signed (`jle`), so Razorworks dropped the `(uInt)l` cast (or made `z` an int: same code).
Left: the spill slot of register parameter `d` (ECX). Original: `d` nearest EBP of its group (ebp'+0x26), `b`/`n`
farthest; ours puts `d` farthest (+0xe), everything else 4 bytes up. Parameter temps are created at declaration
in parameter order (cg bldcall.c `DoParmDecl` -> `SAllocUserTemp`), so this is the ShellSort perturbation, not
first use. Ruled out: K&R declaration order (d first/last), ANSI header, `d` types (`uInt *`, no const,
`register`), `*(d + ...)` spelling.

## `compress_block` (0x4053c0, zlib trees.c): stack slots

Instructions identical; two pairs of 4-byte stack slots swapped: `lx`/`dtree` (original lx at ebp-0x1c, dtree at
-0x18) and the two live ranges of `code` (length code -0x10, distance code -0xc in the original). Getting there:
the literal `send_code(s, lc, ltree)` must be `{ ct_data *t = &ltree[lc]; send_bits(s, t->Code, t->Len); }`, which
stops our compiler tail-merging two identical send_bits blocks (0x60 bytes). Ruled out for the slots: all 120
orders of the five local declarations, renaming `lx`/`dtree`, ANSI vs K&R header, parameter declaration order,
separate variables for the two `code`/`extra` uses, the same temp pattern on the other send_code calls, `register`,
`lx` assigned instead of initialised. Moving the temp `t` to function scope does move slots (but breaks other code).

## `huft_build` (0x407400): what the slot map shows

Mapping original to our offsets instruction by instruction: the two 64-byte arrays `c` and `x` are swapped (original
`c` farthest from EBP), and two 4-byte scalars (original ebp'+0x2e and +0x4e, the latter 7 uses) are allocated last
in ours, in the middle in the original. Dead "touch" statements at the top (`f = 0;`, `xp = 0;`, `q = 0;`, `y = 0;`)
move slots without changing code: greedy search over them gets from 127 to 89 differing instructions, then
plateaus. Not plausible source anyway; recorded only as proof that first-use order decides. FR2's stabs list the
locals flattened (no block scopes), so they don't help here.

Also ruled out for compress_block: 96 send_bits/put_short macro variants (1.1.x/1.2.x spellings, casts, no `len`/`val` temps), 256 combinations of small statement edits (all compile identically), the temp pointer in the send_code macro for every call site, `-d2` (changes code). **The C++ compiler is out:** 11.0c `wpp386` (cpp_binnt.zip, same flags, ANSI-fied source) drops the call to the empty `tr_static_init`, which the original keeps; zlib was compiled as C.

## Stack-slot search, round 3 (huft_build and compress_block)

Measured with `tools/slotscore.py` (wrong slots, code shape kept identical). huft_build starts at 23/38 wrong slots:
the `c`/`x` arrays swapped, and `k` (+0x4e) and `a` (+0x2e) allocated last. Findings:
- Scalar and aggregate declaration order both matter in huft_build (the old "declaration order ruled out" was a
  byte-score artefact). compress_block's slots don't move for any of its 120 declaration orders.
- `uInt f = 0;` (or any early first use of `f`) fixes `k`: 23 -> 14. An early dead reference to `u` fixes the arrays:
  14 -> 4. Neither has a plausible source form found yet.
- A hill-climb over declaration order plus `= 0` initialisers (3 seeds, 33k compiles) bottoms out at 7: arrays and `k`
  right, `a` still allocated last in every configuration. The best orders are scrambled lists nobody would write.
- Not it: FR2's stabs order of the locals (a c f mask x xp g h l y z i j p k w r q u), the 144 orderings of the
  "keep compilers happy" init block, `register`/`const` on params, declaration initialisers in compress_block (those
  change its code), flags (removing/swapping each default flag; `-ol` would enable live-range splitting, also no).
- Compiler facts: a local's temp is created at its first reference during code generation (makeaddr.c
  `SAllocUserTemp`, lazily), new temps are prepended; live-range splitting (splitvar.c) only runs with `-ol`.

### How Watcom orders stack slots (Open Watcom cg source, bld/cg/intel/c/x86temps.c and cg/c/temps.c)

`AssignOtherLocals` sorts the temp list with `TempAllocBefore`: smaller size first, then nothing (ties keep list
order, apart from what ShellSort's gapped swaps do when a smaller temp moves forward). `SetTempLocation` hands out
`-(running total)`, so the first temp allocated is nearest EBP. So among same-size temps the order is the order of
the cg's name list (creation order), perturbed by any 1/2-byte temps (e.g. the `put_short` byte temp at ebp-4)
being moved to the front. Front-end declaration order and names don't reach it; what creates temps in a different
order (block-scoped variables, live-range splits, extra expression temps) does.
Details: the front end declares autos in list order (cgen.c `CDoAutoDecl`), but declaration order demonstrably has
no effect, so the back end creates each temp at its first use. `AllocName` prepends (newest at head). The sort is
`ShellSort` in cg/c/cgsrtlst.c: `gap = length; adjust = 1; do { adjust = !adjust; gap = gap/2 + adjust; do { swap
pass i = 0..length-gap-1, swap when before(a[i+gap], a[i]) } while (swap); } while (gap != 1);` then the list is
rebuilt head = a[0], and `SetTempLocation` gives the head the slot nearest EBP. Simulating this needs the full temp
list, compiler temps included, which we can't see; empirically, statements that add an early first use move slots.

## get_time_in_milliseconds / get_time_in_tenths_of_milliseconds (0x40b1b0, 0x40b290, src/unnamed/frametime.c)

Same control flow and instructions as the original (including the never-set local `check` in EDI); left:
- 0x40b1b0: the 64-bit difference `count - timer_base.count` goes through its own 8-byte slot (ebp-0x1c) in the
  original, with the low half in EDX; ours shares the slot used for `elapsed`/`count`/the return conversion and
  puts the low half in EAX. The frame is 8 bytes larger in the original.
- 0x40b290: the original also has an 8-byte slot (ebp-0x1c) that nothing references; EBX/ESI roles for the two
  copies of `elapsed` are swapped; `ms` sits farther from EBP than the shared temp.
- Both: in the fallback the original does `fild elapsed; fmul 0.001` before loading `count`; ours loads `count` first.
Ruled out: all 24 orders of the four local declarations, `ms` block-scoped, `(DWORD)` casts on the return,
the expression written twice instead of `ms`, a named `__int64 difference` (compiles identically), a
`LARGE_INTEGER difference` (fixes some slots but copies through memory), `ms *= 1000.0` as a separate statement
(what fixed update_frame_time), `abs` operand spellings (`(int)elapsed`, `(long)`, swapped), and fallback spellings
(`(double)` casts, `(__int64)` on the product, `-=` on a copied count, factors reordered).

## create_linked_list (0x42ebe0, src/modules5/misc/linklist.c)

3 bytes differ, one register: the original keeps system_linked_lists in ESI (`mov esi,[0x58f400]; test esi,esi`,
`mov [esi+0x1c],ecx`), ours uses EDX. Assignment in the condition `if ((new_list->n = n) > 0)` took it from 31 to 3
(the original multiplies with the value still in EAX). Ruled out for the last register: all 24 orders of the four
field stores, every order of the head-linking statements, a block-scoped head temporary, `!= NULL`/`{} else`
forms, block-scoped or unsigned size temp, extra/register/volatile locals, parameter types (char traverse,
unsigned/short count, void* unused), 1-3 unused stack params, cast/`sizeof(*p)` on the allocation, operand order
of the size, and extra -o flags (r l l+ c i b m p e u k).
Also no effect (Dec 14): the gameplay.c trick of type-punned copies (`*(int *)&` / `*(char *)&`) on every field store,
casts on the byte stores, `*(int *)&system_linked_lists` in the test, `return system_linked_lists`.

## initialise_track_database (0x523150, src/fr3/source/database/db_track.c)

12 bytes off, all in the FILE_TAG_TRACK case. The original stores `prev_list_element = new_element` after the
`get_next_file_string` call (`mov [ebp-0x20],ecx` between loading `index` for track_id and the in_use store),
with new_element in ECX and current_track in EDI. Writing the assignment after the call flips those two registers
for the whole function (136 bytes); writing it before the call (current source) gets every register right but
leaves the store before the call. Fixed on the way: `current_track = NULL;` must come before the file load (after
`prev_list_element = NULL;`), and the three difficulty zeros go [2], [0], [1]. Ruled out: declaration order (all
24), FR2's function-scope `tag`/`name`/`wname`/`new_element`, function-scope `i`/`difficulty`, case order (TRACK
first/last), `for (;;)`, memset/NULL order, `track_id = index++`, every order of the four statements after the
string read, current_track assigned after the read or via `((DATABASE_TRACK *)(new_element + 1))->name`.
Second round: with the store after the call *and* `current_track = NULL` before the load, everything up to the
difficulty loop matches; only that loop differs (ours puts `difficulty` in ECX and stores `[edi+ecx*4+0x7c]`, the
original keeps it in EDX and builds `ecx = edi + difficulty*4` once). Declaring `unsigned char difficulty` (or
`char`) gives the original's pointer form and is 7 bytes off (only the zero-extension `xor eax,eax; mov al,dl`
remains): so the original index is a full int that the allocator handles like that. No int spelling found yet:
unsigned/long/short, block/case/function scope at every declaration position (48), every zero-store order,
separate `float[4]` arrays, a `float *data` pointer, `do { } while (tag != FILE_TAG_END)`, function-scope tag,
element derived from current_track (168 TRACK-case variants swept).

## initialise_tyre_database (0x521e50, src/fr3/source/database/db_tyre.c)

The rest of db_tyre.c matches. Three changes bring the init to one differing loop, but that loop makes it 7 bytes
too long, which pushes every later function past a 16-byte boundary (0/14 instead of 13/14), so they're not applied:

1. Both row loops with flat indexing: `lateral_combined_values[0][index * NUMBER_OF_LATERAL_COLUMNS + column]`,
   and the same for longitudinal (`[0][index * N]` for column 0, `[0][index * N + column]` in the inner loop).
   That gives the original's strength reduction (row start/end offsets, counter in `[ebp-0x20]`) exactly.
2. The SOUND_INFO case moved to the end of the switch, after WIDTH, keeping TYPE/END first and the rest
   alphabetical. That fixes the TYPE case (`index` in ESI), the sound registers (type in EDI and
   `[ebp-0x24]`, count in `[ebp-0x28]`), the frame size and the camber loop.
3. Then only VERTICAL_LOAD's loop is left: ours computes `lea eax,[edx*4]` after the float call and loads the
   counter late; the original loads `[ebp-0x20]` into EDI before the call and stores `fstp [eax+edx*4]`. CAMBER_THRUST,
   with identical source, matches. Ruled out: moving VERTICAL_LOAD to every case position, function-scope `point`
   (for one, two or all three loops), `unsigned point`, a pointer local (right length but loads too early), an
   index expression in the subscript, a float temp, `do`/`while` loops, `!=`/`<=`/`++index`, a separate counter.
4. Why (Open Watcom cg source, `bld/cg`): the subscript is an explicit `SHL point,2 => T` until after register
   allocation; `BuildIndex` (sib.c, in `PostOptimize`) folds it into `[base+edx*4]` only if EDX survives to the
   store. In the camber loop `point` is allocated before `T` (T takes EDX too, the base gets EAX, fold works). In the
   vertical loop `T` comes first and takes EAX, so the base gets EDX and the fold fails. The order comes from
   `AssignConflicts` sorting conflicts by savings with `ShellSort` (cgsrtlst.c), which is unstable: tied conflicts
   are ordered by the size and order of the whole list, not by anything local to the loop. Also limited global bits
   (`AssignGlobalBits`) put conflicts ON_HOLD by a savings-sorted temp list. Removing any one of a dozen unrelated
   cases flips it; no code-neutral rewrite found does. Ruled out as well (Dec 2026): 12,779 case and
   declaration orders (annealing), merging loop locals into shared function-scope ones (63 combinations), every
   spelling of the TYPE case and of the malloc/memset sizes, `register`, casts on `point`, int locals in other
   cases, adding extra cases, 8 single-flag changes, Open Watcom 1.0/1.1 (same output). Next step if resumed: build
   a cg that prints the sorted conflict list (savings, names) and see what the original's list must have been.

## calculate_crossfade_volume (0x520400, src/fr3/source/database/db_crsnd.c)

Instructions match; only stack slots differ (10 lines). The original's slots, highest first (= created first):
range of branch 2 (0x24), branch 2's inner ternary temp (0x20), t1 (0x1c), t2 (0x18), branch 1's inner temp (0x14),
range of branch 1 (0x10), clamp results c1 (0xc) and c2 (8), an unused slot (4), volume (0). Ours has range1 at 0x24
and range2 at 0x14. What got the instructions right: the reciprocal as a variable (`scale = 1.0f / range;
t = scale * (x - points[1]);` gives the original's `fld1; fld x; fsub; fxch; fdiv`), function-scope `scale` (frame
0x28), clamp into a separate `c`. Ruled out: all orders of the function-scope declarations, range block-scoped /
assigned in the condition / CSE'd per branch (all 16 combinations), variables reused across roles (range, t, c, scale
holding the difference or the clamp, 4^4 combinations).

## db_body.c (object 539, 0x51df00-0x51ee45): 11/14

Names and structs from FR2's db_body.c; FR3-only functions have our names. Left: `initialise_body_database`,
`get_closest_database_body` (slots only, see below), and `calculate_body_dimensions_from_collision_spheres` (only the
slots of `value`'s split pieces differ). The init is 7 bytes short (ends 0x51e653, original 0x51e65a). Alignment
padding hides that, so the later functions sit at the right addresses. Sphere append solved: one
`new_sphere->next = NULL;` after the if/else (the compiler duplicates it into both branches as a constant store;
written in each branch, it reused EDI, known to be zero). Still open in the init: the area block (8 bytes, below),
`tag` in ECX where the original has ESI, and stack slots. Found earlier: `new_mass = &database_point_mass[n]; n++;`
as two statements, `inherit_name` declared before `name`, `(float)(fabs(a) + fabs(b)) * 0.5f`.

`get_closest_database_body`: code identical except stack slots (21 of 25 wrong) and the frame (0x68 vs 0x64).
Found: `ratio1 = fabs(ratio1 * ratio2 * ratio3); error = fabs(1.0f - ratio1);` (the float product goes through
memory; a fresh `float product` or a reused dead float stays in an FPU register). All locals at function scope
fixed the parameter registers (x_scale in EDI). The original gives the product its own slot (ebp-0x48, ratio1 at
-0x34); ours shares ratio1's. Ours is one 4-byte slot short, so the `double` compare temp gets padded to -0x70
(original -0x6c). Any other variable for the product (scale, unused, body_*_to_*, ratio2) is cached in the FPU.
Orders of the four `best_*` assignments: all 24 tried, none moves the slots.

`calculate_body_dimensions_from_collision_spheres`: only the four y/z pieces of `value` sit in rotated slots
(original y- -0x1c, y+ -0x18, z- -0x14, z+ -0x24). `value` at function scope (any declaration position) is no better; nor are the unused `x`/`y`/`z` locals for the per-axis pieces (any subset), nor a block-scoped `float value` per piece.

Area block, ruled out (Dec 14): `(float)sqrt`, `width*width` split into statements, no casts (0.5 turns into a qword),
width/depth at function scope or reusing x/y/z, `#pragma aux` fsqrt (float/double, any `modify`), `-fpr`, `-fp3`,
`-fpi87`. Closest so far: width/depth as `float size[2]` or VECTOR members. That reproduces the early
`fstp [width]`, but depth is still CSE'd (`fst [d]; fmul [d]`) where the original flushes rh, then d, and
reloads both (`fld [w]; fmul st,st; fld [d]; fmul st,st`). In OW i87sched.c `CacheTemps`, a user variable stays
in memory only if it is USE_ADDRESS, killed by a non-x87 access in the block, used in another block while defined
here, or fails `StackBetween`. One of those must apply to width, depth and rh in the original.

## func_432e00 (0x432e00, src/modules5/network/netpac.c): 1 byte

The packet pool's init loop. The original has `lea edx, [ecx+eax]` (offset + base) for the second call's
`&data_58f66c[i]`, ours `lea edx, [eax+ecx]`; everything else is identical. Ruled out: every mix of `&a[i]`, `a + i`,
`i + a` and integer arithmetic (int/unsigned) over the three calls, `packet`/`node`/`packets`/`list` locals for each call,
while/do loops, a byte-offset loop counter, static/uninitialised pointer, extra headers, file name length.

## netsys.c (src/modules5/network/pc/netsys.c): 16/18, two with swapped stack slots

- `func_4331e0` (0x4331e0, 7 bytes): the first socket and the result machine swap `[ebp-0x10]` and `[ebp-0x14]`; all
  else is identical. Ruled out: all declaration orders, one or two socket variables, nested/goto/early-return error paths,
  `if/else` assignment of `server`. The ternary `server = !machine ? func_432330() : machine;` gives the right slots but
  another block order.
- `func_433980` (0x433980, 4 bytes): the hoisted `packet.data + 4` and `session->criteria` swap `[ebp-0x18]` and
  `[ebp-0x20]`. Ruled out: declaration orders and scopes of `data`, locals for the two source pointers, `data += n` before or
  after the copies, other spellings of the int writes, one shared length temporary.

## Solved, and how (to recognise the pattern next time)

| Function | Symptom | Fix |
| --- | --- | --- |
| net.c `func_430440` | a block that should be out of line comes out in line, register roles follow | `if (node) { ...; if (unwanted) packet = 0; } else packet = 0; if (packet ...)`, a block-scoped `packet` per section |
| net.c `func_430220` | only stack slots differ | `(float)ceil(...)` |
| net.c `func_430a50` | hoisted buffer address one instruction too early, EDI/ESI swapped | a folded outer loop around the receive loop |
| `inflate_blocks`, `lm_init` | two stores swapped (looked like swapped stack slots) | `b = 0; k = 0;` instead of `b = k = 0;` |
| `AsyncRemoveUpdate` | two `xor` zeroings in the wrong order (~60 source variants failed) | flag `-zu` |
| `AsyncAddUpdate` | two stores swapped once `-zu` was on | natural order `fn` then `data` |
| `MFileGetc`, `MFileTell` | memory operand where the original loads into a register first | flag `-fp5` |
| `MFileGets` | EBP used as a data register instead of a frame pointer | flag `-zu` |
| `MemAddAlloc`, `MemRemoveAlloc`, `MFileSeek` | one register choice in a loop / switch | flag `-oh` |
| `play_cd_track_function`, `cd_notify_handler` | TMSF value built in another order, a missing spill, 16 bytes short | `int` minute/second/frame temporaries, then nested `if (ok) {...}` with one `return 1;` at the end instead of early returns |
| `MemCreatePool` | `inc` vs `lea r,[r+1]` on `numPools++` | `handle = pools[n].handle; numPools++; return handle;` |
| `MFileRead` | operand load order | no `bytes` temp: `size * count` written out three times |
| `MFileInflate` | which value got spilled | `size = *src; dst = SafeAlloc(...); src++; srcSize -= 4;` |
| `AlignedAlloc` | ebx/ecx swap, block placement | two statements for the rounding; `if (!(align > 16))` |
| `MFileOpenAligned`, `MemIsValidPool` | branch layout | failure branch written first: `if (fail) return 0; ... return x;` |
| `add_to_gameplay_message_list` | wrong parameter spilled (message_type instead of target); `double force` fixed the registers | copy the float as an int: `*(int *)&p->force = *(int *)&force;` |
| `draw_word_wrapped_text` (fontsys.c) | `x2 - x1` recomputed for the second pass instead of reusing the first pass's copy; `line_count = 0` before the first call | `ok = f(...); line_count = 0; while (ok) { ...; ok = f(...); }` for both passes (not `if (f()) do ... while (f())`) |
| same | registers of two stack params swapped, then a loop-invariant temp in the wrong slot | declaration order (brute force: 336 of 5040 orders), then the invariant as a named local: `centre_x = x1 + (x2 - x1) * 0.5f;` in the loop |
| `get_text_width_limited_sub_string` | `fstp st(0)` where the original stores the float result to a slot nobody reads | assign it to an unused local (`width = get_font_sub_string_from_max_width(...)`) |
| `get_text_tab_limited_sub_string` | an early `return 1` in a loop got its own `mov eax,1` block | `goto done;` to the label before the final `return 1;` |
| `get_font_sub_string_from_max_width`, `get_font_string_length` | NULL path jumps into the float return conversion (`mov [tmp],eax; fld`) with EAX known 0 | `if (!string) return 0;` up front, not `length = 0; if (string) {...} return length;` |
| `get_font_sub_string_from_max_width` | call argument reloaded on both paths after an `if` that stores through pointers | the call written in both branches: `if (c == ' ') { ...; ch = f(*c); } else ch = f(*c);` |
| `get_font_string_length` | loop body placed after the epilogue | `while (c) { if (c == '\n' \|\| c == '\t') break; ...}`; and `last_valid = index;` before the `length +=` (fixed an extra register load) |

## display_message (0x409d00, src/unnamed/winmain.c)

Only the second `safe_strcat` address differs: the original builds `i*0xa00 + &startup_messages` first, then adds
`offset` into EBX (`mov ebx,[offset]; add ebx,eax`). Ours loads the table base into EBX first and adds `offset`
from a new register; the function comes out 2 bytes longer. Ruled out (all give identical code): `offset +` on
either side, `(char *)&startup_messages[i] + offset`, `&startup_messages[i][0][offset]`, explicit
`i * sizeof(startup_messages[0])`, `unsigned offset`, a block-local `char *msg`, a separate index `j`,
`i[startup_messages]`, integer casts `(char *)(offset + (unsigned)startup_messages[i])` in every grouping, a
struct-typed table (`startup_messages[i].language[0]`), `if (separate)` duplicated into both branches. Closest:
`(char *)startup_messages + (i * sizeof(startup_messages[0]) + offset)` (offset loaded first, base added last).
What did help on the way: case order 3, 2, 4, 5; `case 0: case 1: offset = 0; break; default: offset = 0;`;
`int i` bounded by `sizeof(startup_messages) / sizeof(startup_messages[0])` (unsigned compare, keeps `i` in ESI).
Also ruled out (Dec 2026): `*startup_messages[i]`, `(char *)startup_messages[i]`, `&startup_messages[i][0][0]`,
`startup_messages[i][offset / 512]`, `i * sizeof(...) + (char *)startup_messages` in every grouping, `&((char *)
startup_messages)[i * sizeof(...)] + offset`, `(unsigned)`/`(long)` casts on the index (folded away), a separate
`int`/`unsigned j` for the second loop (function- or block-scoped), break-then-`if (i != N)`/`if (i < N)`, `goto`
out of the loop, `long`/`unsigned long` offset, `short`/`char` index types. Lead: declaring `unsigned i` gives the
original's exact sequence at the second strcat (`lea eax,[esi*4]; add eax,esi; shl eax,9; mov ebx,[offset];
add eax,base`), but changes both loops to compare a pointer against `base+0x3c00` and spills `i`. So the
original's index expression is typed or built differently from the loops' `i`; look for a spelling that gives
only that expression unsigned arithmetic (casts on `i` itself are folded).

## BSS layout model (Watcom C front end)

`hashpjw` from the 2002 Open Watcom cscan.c, used as `% 241` for the symbol hash; predicts every within-block order seen:

    h = s[0]; if s[1]: h = (h<<4)+s[1]; loop { h &= 0xfff; next c or stop; h = ((h<<4)+c) ^ (h>>12) & 0xfff;
                                                next c or stop; h = (h<<4)+c; h ^= h>>12 }

## load_controller_database (0x47bc70, src/modules5/input/pc/ctrl_db.c)

Only stack slots differ (12 bytes); the instructions are the same. Original: fp -18, in_controller -1c, data7 -20,
data6 -24, line_number -28, data5 -2c, controller -30, data4 -34. Ruled out: 150 random declaration orders, and the two
counters set before or after create_memory_pool. Not tried: block-scoped locals.

## notify_mouse_event (0x47b030, src/modules5/input/pc/event.c)

4 bytes: the EVENT_TYPE_UP loop keeps &current_event in EDX and the 0 it compares with in EBX; ours swaps them (the other
four loops match). Looks like a global register tie. Ruled out: every order of the assignments in each block, case orders,
loop and condition spellings, scopes of x/y/width/height, the function's opening tests.
