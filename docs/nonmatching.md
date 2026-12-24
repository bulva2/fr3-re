# Open differences

Every function must end byte-identical. This lists the ones that don't yet, with what has been ruled out, so nobody
repeats it.

## `compress_block` (0x4053c0, zlib trees.c): stack slots

Instructions identical; two pairs of 4-byte stack slots swapped: `lx`/`dtree` (original lx at ebp-0x1c, dtree at
-0x18) and the two live ranges of `code` (length code -0x10, distance code -0xc in the original). Getting there:
the literal `send_code(s, lc, ltree)` must be `{ ct_data *t = &ltree[lc]; send_bits(s, t->Code, t->Len); }`, which
stops our compiler tail-merging two identical send_bits blocks (0x60 bytes). Ruled out for the slots: all 120
orders of the five local declarations, renaming `lx`/`dtree`, ANSI vs K&R header, parameter declaration order,
separate variables for the two `code`/`extra` uses, the same temp pattern on the other send_code calls, `register`,
`lx` assigned instead of initialised. Moving the temp `t` to function scope does move slots (but breaks other code).

Dec 2026, from cgtemps.py (the ShellSort model is exact for this function, 276 temps): the six 4-byte slots are
cross-block temps that each get a new location in sorted-list order. Ours: a temp (id167) -8, named `code` -0xc (length
code), compiler temp id177 -0x10 (distance code), `ltree` -0x14, `lx` -0x18, `dtree` -0x1c; the original needs id177 before
`code` and `dtree` before `lx`. No list with one temp removed, two removed, one inserted or two inserted (sizes 1/2/4,
every position) sorts that way, so the original's temp list differs by more than a small edit here. Not tried yet:
the length code as a compiler temp and the distance code as the named one (inlining `_length_code[lc]` changes code).

Dec 23 2026: 10 of 378 instructions by objdis.py. `cgtrace.py --solve` gives 0 by reordering the stack temps alone. FR2's locals are the stock ones in the stock order
(dist, lc, lx, code, extra), so what solved huft_build doesn't apply. The offline model of the temp sorting (exact here) says ours lacks temps; any one of these gives the
original's slots: one more temp with savings of about 120 or more; one more split web created before `code`'s; 6, 15 or 16 temps without savings in one place; 2 more temps in each
of the three send_code()s of the loop. Removing temps never helps. No source form that creates them was found.
Ruled out with the current flags (`-ol+` included), nothing below 10: scopes and declaration orders of all five locals (1,344), own variables for the distance half, `len`/`val` at
function scope; put_short/put_byte spellings (1,680), send_code spellings (3,456), Assert conditions left in as code without effect (5,000), table lookups written again instead of
`code`/`extra` (16,200); climbs over types, loop forms, d_code forms, buffer reads and send_bits statements (70,000); the branches swapped, `while`/`for`, END_BLOCK written out (3,240);
about 80 flag changes; declarations, macros or typedefs in front of the function.
`send_code(s, lc, ltree)` with `int extra;` declared inside the else block also has the right instructions (18 differ, slots only), so the literal's pointer isn't the only way.

Also ruled out for compress_block: 96 send_bits/put_short macro variants (1.1.x/1.2.x spellings, casts, no `len`/`val` temps), 256 combinations of small statement edits (all compile identically), the temp pointer in the send_code macro for every call site, `-d2` (changes code). **The C++ compiler is out:** 11.0c `wpp386` (cpp_binnt.zip, same flags, ANSI-fied source) drops the call to the empty `tr_static_init`, which the original keeps; zlib was compiled as C.

## Stack-slot search, round 3 (compress_block, and huft_build before it was solved)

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

   Dec 21 2026, with cgtrace.py: after changes 1 and 2 as reconstructed then (56 instructions differ: TYPE case index
   ESI/EDI, the vertical loop, both row loops' strength reduction), `cgtrace.py --solve` reaches 0 by reordering the
   register queue and asks for "one more temp" of savings 100520 or 92920 near the END/CAMBER_THRUST cases. Not found
   yet: dead stores there (index/tag/new_element), FR2's function-scope locals (`value` for every `point`, `slip_loop`
   for `column`, `new_element`/`inherit_tyre` at function scope; ~3,000 searchsrc.py combinations). FR2's locals are
   file_ptr, tag, current_tyre, value, index, slip_loop, new_element, inherit_tyre, inherit_name, and block-scoped
   sample_index, index, number. Next: reproduce the exact one-loop state first, then dead stores near the hinted lines.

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

## calculate_power_for_given_top_speed (0x51f9f0, src/fr3/source/database/db_car.c): stack slots

All 268 instructions are the same; only stack slots differ. `vertical_load` and `wheel_power` swap `[ebp-0x30]` and
`[ebp-0x34]`, and the frame is 0x64 bytes or less where the original has 0x68, which moves the wind vector. So the
original has one or two more locals that live in FPU registers (or are set and never read). An unused `float x = 1.0f;`
does take a slot and gives the right frame, but then other slots rotate. Declaration order does move slots here.
Found: `mass_index = CLAMP((int)(...), 0, 8)` in one expression, `vertical_force *= 100.0f;` and `slip_value /= ...;`
as updates of the same local, `delta = area * 5.4f + 0.8f; fmax *= delta;`, and 0.1 as the product of two locals
(a plain `/ 0.1f` becomes `* 10`). Tried: about 40,000 combinations of declaration order, split and merged locals.
FR2's stabs list the locals (ref/fr2, `calculate_power_for_given_top_speed`); about ten of them have no use here yet.

## netsys.c (src/modules5/network/pc/netsys.c): 16/18, two with swapped stack slots

- `func_4331e0` (0x4331e0, 7 bytes): the first socket and the result machine swap `[ebp-0x10]` and `[ebp-0x14]`; all
  else is identical. Ruled out: all declaration orders, one or two socket variables, nested/goto/early-return error paths,
  `if/else` assignment of `server`. The ternary `server = !machine ? func_432330() : machine;` gives the right slots but
  another block order.
- `func_433980` (0x433980, 4 bytes): the hoisted `packet.data + 4` and `session->criteria` swap `[ebp-0x18]` and
  `[ebp-0x20]`. Ruled out: declaration orders and scopes of `data`, locals for the two source pointers, `data += n` before or
  after the copies, other spellings of the int writes, one shared length temporary.


cgtrace.py (Dec 2026): func_433980 is only the slots of two hoisted invariants (`packet.data` -20, `session->name` -18, ours swapped). The slot sort gives the original's order with exactly one more 4-byte name of `packet` created among its 1-byte header fields; `*(int *)&packet.header.id` accesses, `(char)1` and 20,000 auto/hand spellings did not get there.
## d3dvert.c func_416bb0 / func_416d60 (twins): 5 instructions each

`index_count = vertex_count = 0;` (one chained statement) fixed the index-buffer half (10 -> 5): the lock result is now pushed
straight from EAX. Left: the slot pointer. The original keeps it in EAX for the counts, then `mov edx,eax`, the two key dwords
through EAX, `mov eax,edx` before `->vertices`. Ours copies it to EDX right after the address computation (and stores the global
before loading `vertex_data`). The key copies come out of the code generator with a hard EAX scratch before register allocation
(`cgtrace --ir`), so our pointer temp can't have EAX; the original looks like a temp that kept EAX and was moved out of the way
afterwards. `data_5b6660->key = key;` gives the original everywhere except the copy itself (movsd through ESI/EDI): every 8-byte
struct type tried (int pairs, `__int64`, `double`, floats, char/short arrays, 4-byte struct halves, packing 1/2, volatile, an
array `key[1]`) and `memcpy`/`memmove` with `<string.h>` copy with movsd. Also ruled out this time: 2,187 mixes of
global/`data_5b37a0[index]`/`slot` for each of the seven references, a pointer local introduced mid-block, `k = &key` spellings,
`int key[2]`, key field types (`void *`, unsigned), defining the globals in this file, a `static` helper (not inlined with our
flags), 40,000 `auto` + hand toggles. Pointer stores never make Watcom reload the global here (probe), so separate temps don't
come from aliasing. The original's `__LINE__`s (221/230 and 335/344) put the twins 114 lines apart: the source had ~40 more lines
per function than ours (comments or dead code).

## line16.c (object 58): put_pixel 2 instructions

func_41ba30 (Bresenham) matches: test `dx < 0` first, then `dy < 0`, each written-first branch the negative one; `ady = dy;` at the
start of each dx branch and `ndy = -dy;` in each dy<0 branch as function-scope locals (Watcom splits them into the four slots);
`error += ady; x1--;` order in the steep loops; colour through a local `unsigned short pixel = colour;` (otherwise the parameter
move lands at the top instead of before the fourth `float_to_int`).
func_41ba00: `pitch * y + (int)bits` fixed the x/y registers; the original then adds into EAX (`add eax,edx`), ours into EDX. It
is a savings tie between the multiply's temp and the sum's (`cgtrace --solve` gets 0 by swapping them). Ruled out (~2,000
variants): every order of the sum and the `x * 2` index, casts on each operand, parameter and local types, named
intermediates (`offset`, `row`, `pixel` pointers) in every declaration order, fillpat.c's style (`row += pitch * y`), parameter
reuse (`y *= pitch`, `bits += ...`), a colour local, dead stores of 0/other locals at three places.

## ui_load.c (object 296, 0x4b7390-0x4b779f): 5/7

- `draw_loading_screen` (6 of 191 instructions): only two stack slots, `text_x` (-0x4c) and the inner temp of the `CLAMP` (-0x48), are
  swapped. Declaration orders and scopes were climbed from several starts (all end at 6), also a width local, the inline
  expression (another push sequence), and other spellings of the clamps.
- `start_loading_screen` (4 of 24): the original emits `push 0` for `set_transition_value(0.0f)` last and clears EDX before the
  `__CHP` call; ours pushes first. Statement orders, types, chained assignments, locals and folded blocks don't change it, and
  `cgtrace.py --solve` finds nothing: it is scheduling, not allocation.

## ob_updt.c (object 372, 0x4d9e80-0x4da43b): update_obstacle_entity_fn, 6 instructions

The reset branch keeps the track object in EDX (raw in ECX) where the original has EBX (raw in EDX); everything else
matches, func_4da3d0 and the overload match by instructions. `cgtrace.py --solve` finds no creation order that fixes it
("not an ordering problem"). Ruled out: the track object as a separate block local or reused function-scope local,
nested/swapped `valid_to_reset && track_object`, valid_to_reset/car_en/flag at function scope, `func_464190(en->data->x)`,
dead stores, ~20,000 searchsrc.py variants (auto and ref/ob_updt/t1-t5.py). What got it from 162 to 6: a block-scoped
`track` for the first call, a `released` local for the last release, `VECTOR *position = &car->viewpoint.position;`
first in the car loop (FR2's register `pos`), member-by-member copies in natural order, `sqr_interpolant` and the
search's declaration orders.

## Solved, and how (to recognise the pattern next time)

| Function | Symptom | Fix |
| --- | --- | --- |
| func_432e00, initialise_list_type_names, initialise_replay_system, stop_replay_recording | one `lea r,[offset+base]` in a loop, ours `[base+offset]` | the `-ol+` flag (all files): the loop unroller swaps the operands of register adds |
| textscrn.c `func_424170` | width and height in each other's register/slot (savings tie, 16 instructions) | `format = data[i]; screen->format = format;` through a local |
| textscrn.c `func_424310` | the cube-map twin of the above still had `lea`/vtable registers swapped | a dead store `managed = format;`; its `__LINE__`s show one more line than the twin there |
| d3d.c `func_4145c0` | `&viewport` computed after a call instead of before it (savings tie) | a dead store `result = (long)data_5b36f4;` before `GetDeviceCaps` (cgtrace `--solve`: "one more of N") |
| fog.c `func_414c30` | a float copy through EAX late instead of ECX early | `*(int *)&dst = *(int *)&end;` next to the other parameter copy; then store order fixed with match.py |
| `display_message` (winmain.c) | the table address built in other registers, 2 bytes longer (dozens of spellings failed) | it returns `MessageBoxA`'s result (`int`): one more temp at the end of the function breaks a savings tie in the register allocator, which `tools/cgtrace.py --solve` found |
| net.c `func_430440` | a block that should be out of line comes out in line, register roles follow | `if (node) { ...; if (unwanted) packet = 0; } else packet = 0; if (packet ...)`, a block-scoped `packet` per section |
| net.c `func_430220` | only stack slots differ | `(float)ceil(...)` |
| net.c `func_430a50` | hoisted buffer address one instruction too early, EDI/ESI swapped | a folded outer loop around the receive loop |
| netrac.c `network_race_lap` | `lap` and `finished` in each other's registers (59 instructions) | four changes together: `lap = x; lap++;`, the global's store before the field's, `finished = 1;` after the call, the packet's id read into a local first |
| `deinitialise_game_memory_pools` | a loop stores 0, then a constant, to the same element | the six bitfields assigned one by one (and the loop's braces, which our source had lost) |
| savelist.c `unpack_save_list` | slots of `i` and the hoisted `i * 12` swapped, two registers (40,000 variants with a `for` loop failed) | `if (n > 0) { do { ... } while (i < n); }` together with `save_list[i].id == id` |
| tool.c `select_tool_tab` | every register loaded for a `push [mem]` rotated (8 instructions; 95,000 variants failed) | a repeated `message.type = ...` before the first call: the store goes away but takes a step of the scratch register rover |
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
| `give_session_cars_to_computer` | a value loaded into EDI although EAX, EBX and ESI are free, then moved to EAX for the call | no local at all: the field written out in both the test and the call (the compiler's own shared temporary lands there) |
| `give_car_to_player`, `give_car_to_computer` | a value loaded into EDX, then copied to EBX | the test reads the field, a local declared inside the `if` reads it again: `if (d->player_index != -1) { int player_index = d->player_index; ...` |
| `func_4ebaa0` (ss_dt.c) | the same, plus an index temporary in ESI instead of EBX | the same local inside the `if`, a pointer to the array (`cars = raw->player_cars`), and `director = 0;` before the first-child call |
| `save_game_data` | two registers swapped | `if (enough \|\| exists == 1 \|\| exists == -103) { ... } else { failure }`, not the failure condition first |
| `internal_load_game_header`, `internal_load_game_data`, `internal_save_game_header` | parameter spill slots swapped, a second copy of the buffer pointer | one typed pointer (`SAVE_STRUCT *save_data`, `&save_data->pack_data` written out each time) with FR2's `data_size`/`actual_size` instead of `void *buffer`, `int *save_data` and `pack_data` |
| `get_memory_card_system_name` | `xor ax,ax` before `shr eax,16` missing | `port = (port & 0xffff0000) >> 16;` assigned back to the parameter, after `slot = port & 0xffff;`; in an initialiser or a bitfield the mask is folded away |
| `get_text_width_limited_sub_string` | `fstp st(0)` where the original stores the float result to a slot nobody reads | assign it to an unused local (`width = get_font_sub_string_from_max_width(...)`) |
| db_track.c `initialise_track_database` | a store that belongs after a call; moving it flips two registers for the whole function | three changes at once: the store after the call, the inner loop's unused result kept (`tag = get_next_file_tag(...)`), and `prev_list_element` declared before `current_track` |
| linklist.c `create_linked_list` | one register (`system_linked_lists` in EDX, not ESI); every single change ruled out | two changes at once: the count stored and tested in two statements, and `size = a + b; size *= n;` instead of one expression |
| file_asc.c `get_next_text_file_word` | two stack slots rotated and one register; types, scopes and declaration orders don't help | both `return 1;` inside the loops were `break;` (changing only one does nothing) |
| file_bin.c `read_raw_bin_file_tag_value` | ECX/ESI swapped between two locals | `last_c == '/'` (not `== current_char[0]`), `text[n] = c; n++;` instead of `*text++`, and `last_c = 0; in_comment = 0;` in that order |
| file_bin.c tag readers | only stack slots differ | FR2's types: `char current_char;` passed as `&current_char` in two functions, `char current_char[2]` in another |
| file_uni.c `get_next_unicode_file_string` | the code after the loop belongs before the loop body | `while (1) { if (done) break; ...` instead of `while (!done)` |
| db_car.c `initialise_car_database` | two stack slots swapped (`index`, `prev_list_element`); 12,000 declaration orders, scopes and spellings fail | shuffle the `case` order, scored by slot order: found in 144 compiles (`AI_LATERAL_GRIP_MODIFIER` near the end) |
| ctrl_db.c `load_controller_database` | only stack slots differ (12 bytes), 150 random declaration orders fail | hill climb over order **and** scope: `action` and `end` scoped to the loop (12 -> 2), then `in_controller = 0; controller = 0;` swapped (2 -> 0) |
| db_crsnd.c `calculate_crossfade_volume` | only stack slots differ (10 lines); orders, scopes and shared variables each ruled out alone | search scope, order and spelling together, each branch on its own: `if`/`else` around the clamp, own `t2`/`c2`/`range2` in the second branch, `if (!(range > 0.0f))` in the first only |
| `get_text_tab_limited_sub_string` | an early `return 1` in a loop got its own `mov eax,1` block | `goto done;` to the label before the final `return 1;` |
| `get_font_sub_string_from_max_width`, `get_font_string_length` | NULL path jumps into the float return conversion (`mov [tmp],eax; fld`) with EAX known 0 | `if (!string) return 0;` up front, not `length = 0; if (string) {...} return length;` |
| `get_font_sub_string_from_max_width` | call argument reloaded on both paths after an `if` that stores through pointers | the call written in both branches: `if (c == ' ') { ...; ch = f(*c); } else ch = f(*c);` |
| `get_font_string_length` | loop body placed after the epilogue | `while (c) { if (c == '\n' \|\| c == '\t') break; ...}`; and `last_valid = index;` before the `length +=` (fixed an extra register load) |
| area.c `get_ui_object_bounded_X_t_value` | one register too many (EBX) and rotated ternary temps; no clamp spelling helped | FR2's third local `start_time` (`start_time = f(); t = (start_time - g()) / length;`), `if (length > 0) {...; t = clamp;} else t = 0.0f; return t;`, FR2's declaration order per function |
| ar_txt.c/tx_txt.c `set_X_ui_object_text` | 2 bytes short: the NULL-text path lacks a `je` right over a `jne` on the same value | the test is nested twice (`if (x->text) { if (x->text) memset(...); }`), and the allocation is written in both branches of `if (x->text) { if (too short) { free; alloc; } } else alloc;` |
| ar_txt.c/tx_txt.c `set_X_ui_object_add_text` | the text parameter on the stack instead of EDI, the length the other way round | two length locals and their sum written out at every use (`text_length + length + 1`) instead of one total |
| set_ui_object_attributes (0x47ec70): only stack slots wrong | declaration order and scope of the locals; `tools/cgtemps.py` reads the compiler's own list of temps, which the slots follow exactly |
| uiscript.c `read_ui_designer_script_file` | every register differs, each case alone looks right | FR2's `eof` loop flag (`while (!eof)`, `eof = 1` on FILE_TAG_END), found by dumping the register allocator's conflict list and searching list edits offline; then 7 slots -> 2 by declaration order alone |
| frametime.c `get_time_in_milliseconds`, `get_time_in_tenths_of_milliseconds` | 64-bit difference in the wrong 8-byte slot (or sharing one), EBX/ESI swapped, fallback loads `count` before `fild elapsed`; 24 declaration orders and many spellings ruled out | one function-scope `double` reused for the fallback (`time = elapsed * 0.001; ... - time * freq`), and the counter value built in three statements: `time = count - base; time *= counter_tick_period; time *= 1000.0;`. Mechanism (cg temps.c `AllocNewLocal`/`ReUsableStack`): block-local temps reuse the first stack entry whose live range they don't overlap, in sorted-list order, so the difference temp only takes the fallback double's slot when it is sorted before the fallback's own 64-bit temps |
| tracklin.c `initialise_track_racing_line` (0x467f90) | two 16-byte vectors in each other's slots; 30,000 compiles of orders, scopes and spellings around the best version stayed there | the scopes were wrong: a new start from 4,000 random scope assignments, scored by the number of variables in a wrong slot; then the offline slot model gave the declaration order. Final form: counters, `interpolant` and `cos_angle` at function scope, the second loop's four vectors in its own block, `do { ... } while (!finished);` |
| psdread.c `load_psd_file_from_memory` (0x41be00) | EBX/ECX tie in the pixel loop and the slot order (26 instructions) | the parameter itself is the running pointer and a local keeps the start (16 -> 4), `&data[i]` instead of `data + i`, `unsigned char pixel_data = *p++; *ptr = pixel_data;`, a counter of its own for each channel loop |
| textuser.c `install_rgb_image` | a 16-bit store reloads its value from the slot first (10,000 variants) | the value is an `unsigned short` local, not `unsigned int` |
| textuser.c `install_one_bit_alpha_image` | jumps between "one register wrong" and "two slots swapped" | collect variants that are 0 without slots, then climb on `200 * (difference without slots) + difference` over function, branch and row scope; a dead `y = 0;` |
| 3dcamera.c (curve functions) | `fld [x]; fld y; fcompp` instead of `fcomp [y]` | Maya's `animEngine` code with `float` constants and `(float)fabs(x)` |
| d3dwrap.c `create_d3d_index_buffer` | a flag tested in a register instead of in memory (12 instructions) | the flag is `volatile` (another thread sets it) |
| cr_creat.c `update_car_network_data` | a pointer's `lea` in EDI right before its use, ours in EDX (59 instructions) | the pointer is assigned before the three calls in front of it |
| parteff.c `load_particle_effect_file` (0x469bd0) | `test edx,eax` against `test eax,edx`, and `mov eax,ecx; lea ecx,[line]; add` against `lea eax,[line]; add eax,ecx`; 45,000 variants stayed at 3 instructions | the mask written first with a local copy of the flags: `unsigned int properties = ...; if ((1 << property) & ~properties)`. The mask first *without* the local scored worse (7), so every climb left it. `buffer` at function scope gave the slots |

## BSS layout model (Watcom C front end)

The symbol hash, checked against 600 compiles (snd_init.c): `h = 0; for each c: h = (h<<4)+c; h = (h ^ (h>>12)) & 0xfff;`
then `h % 241`, ascending within a block.

## notify_mouse_event (0x47b030, src/modules5/input/pc/event.c)

4 bytes: the EVENT_TYPE_UP loop keeps &current_event in EDX and the 0 it compares with in EBX; ours swaps them (the other
four loops match). Looks like a global register tie. Ruled out: every order of the assignments in each block, case orders,
loop and condition spellings, scopes of x/y/width/height, the function's opening tests.

## calculate_sound_instance_sort_order (0x474270, src/modules5/sound/pc/soundsys.c)

7 bytes, registers only: the listener that is tested and used for the x difference is in EDI (ours: another register) and the 0.0f of the
clamp in EDX. Ruled out, 100,000 random combinations and 44,800 listed ones: a listener local in every scope, the test's
spellings and order, the clamp as if/ternary/CLAMP, the distance as a local, every grouping of the final product, the volumes
as two locals, one or an array, declaration orders. Closest: `(listener = group->listener) != 0` in the test (5 instructions).
Lead: soundsys.c's other such cases were globals that belonged in a struct.

## set_ui_object_flags_default_functions (0x4812f0, src/modules5/ui/ui_sys/ui_funcs/ui_flags.c): store scheduling

Bytes and length match; 58 relocations point at other tables because the stores come out in another order. Known: the original
stores 92 of the 96 tables (not y_graphic_offset set/get, get_animating_position_flag, set_animating_size_flag; written as
copy-paste duplicates or left out, same code), and the BSS layout is right (debug.h included after ui_object.h). The stores
form two rotated runs (first-written last in each) split by `add eax, 4`: the original splits before x_justify_offset
(74 statements first), ours after 38 statements, and the id/real-colour reload chain (EDI) goes at the end of the first run.
Our split doesn't follow the statement count (82 statements: still 38; 62: no split, `add` first). Suspects: cg
`INS_PER_BLOCK` 75 (makeblk.c `BlkTooBig`) and inssched.c `DEPS_IN_BLOCK` 20. Ruled out: every position of the id pair and the
real-colour group (7,900 variants), loop counter types.

## read_ui_designer_script_file (0x47db00, src/modules5/ui/ui_sys/uiscript.c): 2 stack slots

All registers and instructions match; 2 four-byte stack slots are wrong: `tag` (ours -0x3c, original -0x30) and the spill
temp of TEXT's `text_array_size` (ours -0x30, original -0x44). What fixed the registers (do not undo):
- FR2's `eof` local: `while (!eof)`, `case FILE_TAG_END: eof = 1; break;` and the file closed after the loop. Found by dumping
  the register allocator's conflict list (breakpoint at 0x694720ea in wccd386.dll, the SortList call of SortConflicts; node:
  next@0, name@8, start_block@0xc, savings@0x14) and searching offline for the list edit that gives the original's order.
- INHERIT as `if (prototype) ... else error`; `text_enum = 0;` before the text array calls; `parent_object`,
  `current_parent_index` and `current_object` scoped to the `if (tag_file.file)` block; OFFSET_TIME and TIME_LENGTH through
  a `float value` local; `usage_flags = get_next_file_int(&tag_file) ? 2 : 1`. Together these also put every array of the
  other cases on its slot.

Slots 7 -> 2, by declaration order only: `current_object`, `current_parent_index`, `parent_object` in the `if` block, `i`
last in the function's list, CONNECTION's pointers declared up, left, down, right, this (between the arrays, as in the
source), and `load_type` before `usage_flags` in CREATE_TEXTURE_GRAPHIC. Of the earlier 4-slot
climb (unused colour `char`s, casts, `!= 0` tests, `x`/`y`, separate `break`s, `usage_index`, `enum` tag) nothing else
mattered. The zeros at the start are `object_count = 0; screen = 0; first_object = 0;` (the original's store order; the slot
score can't see it, checked on the bytes).

Why 4-byte slots move with declaration order: the symbol temps near the head of the temp list are in the order the register
allocator gave up on them (the conflict list sorted by savings, ties broken by an unstable shell sort), so moving a declaration
moves its conflict. The 2 left need a 3-way rotation of the temp list (tag, the text_array_size spill, an unused float of a
SIZE case); no single list move, insertion, deletion or swap gives it (ref/uiscript-search: edit3.py, edit5.py, swap.py).
30,000 orders of the top-level and `if`-block declarations, every order of the TEXT case and the zero stores stop at 2-4.

## create_session_entity_fn (0x4eb430, src/unnamed/ss_creat.c): registers

Two registers swapped: the original keeps `type` in EDI and the returned entity in ESI, ours the other way round. Known: the data is
stored before the type, and memset takes the pointer from a local. Ruled out: about 1,700 spellings (a second entity variable, early
return, parameter types, declaration and statement order).

## get_sound_effect_listener_active (0x4dae10, src/fr3/source/entity/mobile/soundeff/soundeff.c): registers

The index into the function table: the original computes it in EBX and has `active = 0` (EBX) before the NULL test, ours uses EAX while
EBX is taken. Leaving `active` uninitialised gives the original's code without that `xor ebx, ebx`. Ruled out: about 4,000 spellings
(early returns, switch order, one variable for session/director/camera, inner result variable).

## get_director_viewport (0x4e5dd0, src/fr3/source/entity/people/director/director.c): registers, 16 instructions
The original keeps `&data->viewports` in ESI from the start (a local `viewports` fixed that part) and clamps the player count
out of line (`jl` to `xor edx,edx; jmp back`), with the count in EAX until the test. Tried: `if (!(n >= 0))`, `if/else`, `?:`,
`--n`, `MAX`, `<= -1`, separate statements for count and player index, an `aspect` local; searchsrc.py over these (1,500
variants) got to 10 instructions at best.

## tool_game_window_procedure (0x48fce0, src/modules5/tool/tool.c): registers, 14 instructions (8 at best)
Left at 8: `hwnd` is in EBX in the original (ours ESI), and the button-down case widens `left` with `xor ebx,ebx; mov bl,cl` (ours
`mov ebx,ecx; and ebx,0xff`). That is with WM_MOUSEMOVE written before the buttons and `left = 0; right = 0;`
before the button-down comparisons; the source keeps the 14-instruction version, whose length is right (the other one shifts
the next function). Each half was seen alone: the
`xor`/`mov bl` pair with `left = (unsigned char)(msg == ...)` and the locals at function scope, `hwnd` in EBX with `char` locals.
Tried (about 200,000 variants): case order, local types, scopes and order, `?:`, zero first, casts, early outs, `return 0;`
against `break;`, the calls' parameter types.

## wheeleff.c (object 526, src/fr3/source/app3d/wheeleff.c): 18/22

Same instructions and registers apart from what's listed; tens of thousands of declaration orders and spellings tried.

- `update_car_wheel_effects` (0x517bb0): 8 instructions, only the slots of car_position, height and delta_time.
- `get_particle_effect_light_modified_colour` (0x518450): 45 instructions, only slots. The float temporaries are permuted.
- `emit_wheel_smoke` (0x518c30): frame 4 bytes short (0x64, the original 0x68), one unused float local is missing.
- `update_wheel_tyremark` (0x5180e0): `height + 0.02f` reuses height's slot (the original gives it `-0x14`), and the scratch
  registers of the final pushes are one step behind.

## draw3d.c (object 530, src/unnamed/draw3d.c): 21/22 (Dec 23 2026)

`func_51bda0` (0x51bda0, names above the cars): 9 of 330 instructions, stack slots. The best variant has 6: only `[ebp-0x3c]` and `[ebp-0x40]` are exchanged. It needs the car loop
nested in `if (render_info->first_car) { ... }` (as in func_51c250) and `scale = width / length; scale = scale - 0.025f;` as two statements. Reordering the stack list inside the compiler (cgtrace.py)
gives 0, so no expression is wrong. Ruled out, over 150,000 variants of declaration order, scope and spellings together:
- CLAMP of alpha and scale as a ternary, `if`/`else`, with MIN, with a separate `scale2`, with the division inside the macro; alpha in one or two steps, `/= 0.075`;
- locals for the visibility result, `car->inst3d->vp`, the entity and the render list; the string length through `scale` or cast to float; both loop forms for the last car;
- `alpha *= 192.0f` before the store (114 instructions off) and scale clamped before alpha (62) are clearly wrong.
Not tried: inverting the slot permutation (trackqd.c), strictly logical declarations in the nested form. An operand given a local of its own (ui_drrat.c): 13 places, no gain in ten minutes on 9 cores.

`func_51adb0` (0x51adb0) matches, but only with dead stores (`car = NULL; shadow_count = 0;` at the top and at the end of the player loop). With `-ol+` the operands of the adds in a loop are swapped only
while its body has at most about 32 IR instructions; the original's had at least 4 more that vanished later. The code is right, the source shape a guess.

## Did not help: the code generator's memory limit (WCGMEMORY)

`WCGMEMORY=<KB>` caps the cg's memory; past 3/4 of it Open Watcom's cg stops optimising whole routines (`MemLow`, memlimit.c).
Ruled out (Dec 2026, all 339 committed files, 19 open functions) as the cause of the open cases and of the imul/shift edge:
- With our flags the limit is never applied: 1 KB (edge files) and 64, 128, ... 65536 KB (all files) give identical objects.
  It only works with `-oo` ("continue compilation if low on memory"). The compiler does read the variable: `WCGMEMORY=?` and
  `=#` both print `Maximum WCGMEMORY=2049148`, so the default limit is about 2 GB.
- `-oo` alone breaks 23 functions and solves none. With it, 64-448 KB breaks more ("Not enough memory to fully optimize
  procedure" notes, compiler crashes), 512-704 KB still crashes on ui_attrs.c, 712 KB and up changes nothing. No value brings
  any open function closer.
- se_updt.c and ss_dt.c still flip with the length of the file name, at the same lengths whatever the limit is (1 KB to 64 MB).
  The flips come in runs of four lengths, which looks like allocation rounding (addresses or stale heap contents), not a limit.

`FR3_WCGMEMORY=<KB>` sets the variable for every tool that compiles through match.py (no effect without `-oo`).

## `cmpr_fill_race_results` (0x4cb660, ui_cmpr.c): count + 1 and the second loop's set-up

10 instructions differ. The original computes the second loop's `count + 1` (`inc ecx`) before the third `get_ui_object`, and
zeroes the names pointer (`xor edi, edi`) before `func_527660(0)`; ours does both after `cmpr_clear_lists()`. Its spills of
count/player come before the loop's entry test, ours after. Ruled out (~10,000 variants): `count++` or a `total` local at every
position, `i = 0` at every position, `for`/guarded `do` for both loops, `player - 1` in the test instead of the assignment (fixes
EDX but costs one more), random declaration orders, autotoggles. cgtrace `--solve`: not a register-order tie.

## `net_search_draw_loading_bar` (0x4cd4a0, ui_ntser.c): float slots and colour store order

Code shape identical after `float x2` was added and the conversion split (`value = (int)(alpha * 255.0f); value = 255 - value;`,
which puts the `fistp` into value's slot). 30 instructions still differ: stack slots of bar_width/bar_height/t/alpha, the
ternary temp and the int->float temp (original order: bar_width, bar_height, width, height, t, temp, x2, alpha, x, value,
colour, conversion temps), and the colour byte stores (original r, g, a, b). All 720 float declaration orders at function
scope, inner/outer scope mixes and the 24 colour store orders (rgba/argb score worse than a,g,b,r) give the same 30;
cgtrace `--solve` finds no ordering fix.

## `game_options_highlighted_function` (0x4b4dd0, ui_gmopt.c): 9 instructions, a register tie
The tail's `fn_set_ui_object_y_end[bar->type](bar, fn_get_ui_object_y_end[obj->type](obj) ...)` for the menu bar and the left
arrow: the original loads the bar pointer into EDX and dereferences it in place (`mov edx,[bar]; mov edx,[edx]`), ours goes
through EAX. Tried: tail spellings (float local, `offset +` first, `+ 0.0f`), the x/offset computations split into statements
or reordered, declaration orders and scopes (searchsrc auto, climbed twice). cgtrace.py --solve gets to 3 with a temp order
change but finds no source edit for it.

## `state_screen_notify_function` (0x4c38d0, ui_state.c): 18 instructions, list registers swapped
The two list boxes (`LISTBOX1` names, `LISTBOX2` values) sit in EDI/ESI the other way round, and `driver_name`/`rating` swap
ECX and the `[ebp-0x1c]` slot. Swapping the two outer declarations gets from 32 to 18 instructions (searchsrc auto); all 120
orders of the inner declarations, split initialisers, early return / inverted `if`, extra locals for the profile name, the
button text and the colour did not help. cgtrace `--solve` gets to 6 by reordering four temps but finds no source edit.
Dec 20 2026: the screen is FR2's collection status screen (FR2 has this file as ui_state.c: `ui_collection_status_screen`,
`total_percentage_complete`, locals `listbox1`, `listbox2`, `drivername`, `rating`, `button`, `buffer`, `percentage_string` and
`number_of_{cars,modes,tracks,trophies}[_in_collection]`, `*_percentage`; text IDs 0x128-0x12c are FR2's
`TXT_DRIVER_DETAILS_COLLECTED_*` + 126). Adding the eight `number_of_*` locals (set to 2) took it from 33 to 28 instructions;
the `*_percentage` locals and their orders change nothing. cgtrace `--solve` then wants temps 35/39 (the DRIVERNAME/RATING
gets) the other way round and finds no source edit. Beware: fetching LISTBOX2 first or RATING before DRIVERNAME scores 10-13
in searchsrc.py but swaps the string relocations (the original calls LISTBOX1, LISTBOX2, BUTTON1, DRIVERNAME, RATING).
Generators: ref/state-search/.

## `get_ui_viewport_outcode` (0x4258c0, src/unnamed/viewport.c): 9 instructions
Sign bits of `x - x1`, `y - y1`, `x2 - x`, `y2 - y` into bits 0-3. The original computes all four floats first, then loads
them into EDX, EBX, EAX, ECX (saving EBX and ECX) and combines `(l | t) | (r | b)`; left/right come out as `(u >> n) & m`,
top/bottom as `(u & 0x80000000) >> n`. Ours uses one register fewer. Tried: the three bit spellings per term (81 mixes), OR
groupings, int locals per term and per raw value in every order, a 1-bit bitfield struct return (worse). cgtrace `--solve`
stays at 6.

## draw_ui_scrolling_text (0x4a6290, src/unnamed/scrltext.c): 9 instructions, stack slots only

Code is identical; `text_length`, `old_y1` and `x` sit in the wrong slots (ours -0x20/-0x24/-0x38, original -0x24/-0x38/-0x20).
`cgtrace.py --solve` gets 0 by reordering the stack temps and asks for the creation order
`width height scroll old_y1 y2 gap_length old_x2 old_y2 old_x1 text_length x y obj x2 text position` (now `old_y1` is created late and
`x` early). Most of these locals are spilled before the first register pass. Ruled out: hand climbs over declaration order and scope,
and a 45-minute parallel climb over both declaration blocks scored by instructions, then inversions against that order (Dec 2026,
ref/trigs/ordersearch.py).

Dec 20 2026: **declaration order cannot reach it**. 30,000 random permutations of all 17 inner declarations (searchsrc.py) never
beat 9, and neither did 20,000 combinations that also reshaped the dead statements (`time_length`/`zero` assigned instead of `t`,
`scroll = text_length * zero`, the unused locals dropped) or five renamings of `old_y1` and four of `text_length` (so the cg's
creation order does not follow the names either, unlike file-scope statics). A reversed declaration block does move the slots
(10 wrong instead of 3), so the order is a lever, just not one that reaches the original's. Left: the creation order cgtrace asks
for puts `old_y1` where `x` is now, so `old_y1` has to be *first used* earlier and `x` later - a statement shape, not an order.

## load_tga_file (0x425400, src/unnamed/tga.c): 17 instructions

Some stack slots, and ECX/EBX swapped in the row-copy loop (index and `dst`). `--solve` gets 0 with the stack reordered plus one register
tie at line 88 (temps 187/211); it says one temp fewer on lines 89-90 (`dst[i] = src[i];`, `dst -= ...`) flips the tie. Ruled out: 144
spellings of lines 83-91 (pointer/index forms, split `dst` expression), `searchsrc.py auto`, and the 45-minute declaration-order climb.

## get_1d_float_from_catmull_rom_spline (0x42b0a0, src/unnamed/spline.c): 4 instructions

The original multiplies `p2 * weights.x` before `p3 * weights.y`; ours always does the `.y` product first (the code generator
evaluates the operand at the larger offset first, as in vector_xyz_dot_product_function). Everything else is identical.
Ruled out (searchsrc.py, about 6,000 variants): every order of the four terms with both operand orders, all five bracketings,
a `result` local (FR2 has one) set in one expression or accumulated, two-step tangents (`t1 = p3 - p1; t1 *= 0.5f;`, which
fixed the 3-D twin), t1/t2 declaration order, `float weights[4]`, `((float *)&weights)[n]`, casts to float or double, `/ 2.0f`.
`cgtrace.py --solve` finds no register order that helps: it is the expression tree, not allocation.

## unlock_all_rewards (0x498af0, src/fr3/source/unlock/unlock.c): 8 instructions, a lead to 2

A copy of the parameter at the top of the loop body, `int p = driver_profile_index;` then `set_reward_unlocked(type, p, i, 1);`,
takes it from 8 differing instructions to 2: the stack slot ([ebp-0x18]) and every register then match. Left: ours loads the copy at
the loop top (0x498b2d), the original right before the call in the out-of-line block (0x498bc3). Declaring or assigning the copy
inside the `if` folds it away (back to 8). `searchsrc.py auto` plus copy toggles (30,000 variants) stays at 2. Found by a
"copy an unchanged variable into a block-scoped local" generator (Dec 2026); over all 65 open functions it matched none, so it was not kept.

## slerp_quaternion (0x42b3d0, src/unnamed/slerp.c): 14 instructions

The classic Shoemake/Gamasutra slerp, with `float` locals and `(float)` casts on every `acos`/`sin` result (without the casts
the expressions stay double and 30 instructions differ; with them, plus the declaration order below, only the last block does).
The four `from->x * scale0` products are named locals (`ax`-`aw`) and the `to` products are written inline
(`result->x = ax + x * scale1;`): that gives the original's "all four scale0 products, then the scale1 products, then the adds"
shape, with 13 four-byte slots in the original's order.

Left: the original runs out of FPU registers and spills all four of `ax`-`aw` to their slots before adding them back
(`fstp [ebp-0x38]` ... `fadd [ebp-0x38]`); ours keeps two of them in the FPU and uses `faddp`. Ruled out: `x *= scale1`
(the product then reuses x's slot, 33 instructions), separate `bx`-`bw` locals for the scale1 products (17 at best over 3,000 declaration orders: four slots too many),
one expression per component (`from->x * scale0 + x * scale1`, which interleaves the components, 52%), the stock
`float to1[4]` array of the published source (63 instructions), all 576 orders of the `ax`-`aw` and `result->` statements,
and 150,000 declaration orders. `cgtrace.py --solve` gets no further than 14 by reordering, so it is the scheduler's
operand order, not allocation.

## update_mobile_interpolant_and_vertex (0x4d2810, src/unnamed/mb_intrp.c): 37 instructions, a lead to 2

FR2's locals, in FR2's order. A combination run over the declaration order and the order of the six opening
statements (searchsrc.py, 60,000 variants) took it from 59 differing instructions to 37. Left at 37: ESI and EBX
swapped (the `data_8f9e70` pointer against `prev_vertex`), eight 4-byte slots in the wrong places, and three extra
instructions at the top, where ours reloads `previous_interpolant` instead of keeping it in a register.

`cgtrace.py --solve` reaches 2 instructions from here by reordering the stack plus one register tie, and the
creation order it asks for means moving three named locals in the source: `start_interpolant` created before
`previous_interpolant` (which has to end up after `num_track_vertices`), `dot` earlier, and `physics_data` after
`tangent`. `start_interpolant = data->interpolant;` instead of `= previous_interpolant;` frees that ordering
constraint, so the next run should permute all nine head statements with it, not just the six.

The `data:` line is a consequence, not a separate problem: the function's bytes differ, so match.py cannot anchor
the file's CONST and reports all 32 bytes of the float constants as wrong.

## record_model_user_inputs (0x524930, src/unnamed/replay.c): 12 of 564 instructions

The replay recorder: 11 one-bit inputs of `replay->players[id].data_0` read into locals, compared against their stored
copies in a `||` chain (the later tests out of line, after the `ret`), packed a bit at a time, stored back, then the
steering and the two pedals as 8-bit values, each with its own "changed" bit. What the shape needed:

- **one parameter, not two.** The callers (0x5145df, 0x514690) load EDX before the call, but the function saves EDX
  (`push edx`), so EDX is not a parameter: the callers are hoisting it for the call after this one. Declaring the
  second parameter costs 20 instructions, because Watcom then uses EDX freely without saving it.
- **a second local for the index.** `int physics_id = **(signed char **)car_model->data_0; int id = physics_id;` with
  the array indexed by `id`: the original copies the value into another register before every `players[id]` address
  (`mov edx, ecx; lea eax, [edx*4]; ...`), which one local alone does not produce (123 instructions against 50).
- the flags read as `(replay->players[id].data_0 & 0x20) != 0` into `int` locals. Real bitfields (a union with an int
  for the whole-word stores elsewhere) are much worse here (583), and so is writing the expressions into the `||`
  chain instead of locals (317).
- **the eleven locals declared apart from their assignments, in the order 4, 3, 2, 5, 9, 11, 7, 6, 1, 10, 8**, found by
  hill-climbing searchsrc.py over swaps, 3-cycles and rotations (30 instructions to 12). All ten stack slots match now.

Left, both of them scheduling: around the last two store-backs the original loads the next flag's byte into a register
before the previous store and tests the register (ours tests memory afterwards, and keeps flag_11 in EBX, not EDI),
and in the third pedal block the original computes the player address into ECX once (`add ecx, eax`) where ours keeps
the two-register form. `cgtrace.py --solve` reaches 3 instructions by reordering three equal-savings temps (two of them
from the `else pack_unsigned_data(&replay->pack, 0, 1);` line), so a source change that creates one temp more or less
around there should finish it. Ruled out: `flag_10`/`flag_11` instead of re-reading the bits in the store-backs (3,500
combinations of the eleven), a player pointer for the pedal blocks, both operand orders of the pedal comparisons, an
early-return guard instead of the nested `if`, and `(signed char)car_model->data_13[0]` for the steering value (28,
where `*(int *)&car_model->data_5[0xb] >> 24` gives 12).

## restore_completed_goals (0x499ae0, src/fr3/source/unlock/reward.c): `imul` or shifts, 7 instructions

The source is right: it matches byte for byte whenever the compiler hoists the row size (20) into a temp whose address ends in 00
(CLAUDE.md, "`imul` or shifts is an accident of heap addresses"; `tools/mulwatch.py`). The original needs `imul` in add_goal_rewards and
award_goal and shifts in get_next_goal_reward and in this one. `driver.h` and `save.h` give the first three; check_all_goals after it only
fails because of the length. Ruled out: about 10,000 header sets (all single headers, pairs and up to four of the plausible ones, with and
without db_comp.h and db_track.h). Many give this function its shifts, but then not get_next_goal_reward. Spellings of
reset_completed_goals and of this function don't move its address.

## streak.c `draw_streaks` (0x471890): one stack slot (Dec 21 2026)

All 453 instructions and the frame size (0xd4) agree with the stack slots masked. The two float to int conversions (alpha, brightness)
share `[ebp-0x18]`, the first slot, in the original; ours puts them at `[ebp-0x98]`, the last, and every slot between moves by 4 (90
instructions in objdis.py). `cgtrace.py --solve` reaches 0 by reordering alone, so nothing is missing from the code.
The slot list runs in the order the register allocator gives values up, so the original's temporary is given up before `length`
(savings 301; ours has 221), or an earlier small or FPU-only temporary owned the slot and the conversions reused it (`ReUsableStack`, OW temps.c).
Ruled out: about 2,000 spellings of the two conversions (casts, `& 0xff`, `int`/`short`/`char`/`float` intermediates, one or two locals,
unions and `*(unsigned char *)&x`, separate green and blue), 0-12 dead locals, a float local at eleven places, and climbs over the declaration
order for six spellings. `128 - ((int)(...) & 0xff)` is the most natural one but loads a dword where the original loads a byte.

## snow.c (object 146, src/unnamed/snow.c): 7/8 (Dec 23 2026)

update_snow (0x46b4e0) has 4 of 288 instructions different: the stack slots of movement.x and movement.y are swapped (not x and z, as this said before).
- The last two stores (ground_height, age) are in a basic block of their own. `if (particle != 0)` around them and the second `drift.w = 0.0f;` are stand-ins: only the
  block boundary matters, and without the second store the code is still right except for slots.
- cgtemps.py's list says that one 4-byte temp more, or one fewer, at almost any place gives the original's slots, with either form of the source.
- The boundary could be Watcom's 75-instruction limit: without the `if` ours is cut three statements too early (after velocity.x), and `BlockTrim` joins the
  halves again when they have 75 instructions or fewer together. So the original would have about 3 instructions fewer before it and more after it.
- Ruled out: movement as four floats (76 differ), macro spellings of the random numbers, every assignment split through a local (one and two at a time), dead stores, pointer
  locals, `double` locals, and 26 tests that are always true around the last two stores (flag, switch, do/while, pointer; best 6), 12,000 declaration orders and scopes.

## `add_sparks` (0x46bd90, src/unnamed/spark.c, object 147): 12 stack slots

8 of the file's 9 functions match. Here every instruction is right; 12 slots are permuted, all members of four vectors (ours -> original, `[ebp-x]`):
forward_part x 2c -> 24, y 3c -> 44, w 28 -> 40; side_part x 54 -> 3c, y 4c -> 48, w 44 -> 2c; offset x 48 -> 38, y 24 -> 28, z 40 -> 54,
w 38 -> 4c; origin y 5c -> 60, z 60 -> 5c.

- `particles[loop]` flips between `imul` and shifts with the compiler's heap addresses (see CLAUDE.md, `MulToShiftAdd`): a compile that is
  suddenly 50 to 300 instructions off is that, not the variant. Compile it again before judging it.
- The slots follow exactly from the temp list before the sort (187 entries here): shell sort by size, and between two entries of the same
  struct id the higher offset first. This model reproduced the compiler's order entry for entry. Read ids and offsets (+0x10) with one compile
  at a time: parallel compiles have the same heap addresses. The tail of the list is the named locals in reverse declaration order, the
  loop's block first, each vector as one clump (its member entries and its 16-byte entry).
- **Ruled out by enumeration** (all 10! orders of the vectors, with each possible split between function and loop scope, in the model): no
  declaration order of the vectors gives the original for the present statements, nor with 1 or 2 entries fewer or 1 to 3 more at the start,
  in the middle, between the two scopes (more only) or at the end. The entries between the vectors were kept as they are.
  So a statement must be written differently (another set of temps), not another order of declarations.
- Tried by climbing over spellings: both products as `*=` or in one expression, `spark_position = origin; spark_position += offset`,
  RANDOM_RANGE against `RANDOM_FLOAT() * 0.4f - 0.2f`, statement orders of the loop. Lead: enumerate the orders for each spelling in the
  model (7 seconds each in C) instead of compiling random orders.

## 3dconstr.c (object 110, \modules5\3d\3dconstr.c, 0x4361a0-0x436f5f): 20/21 (Dec 23 2026)

Names are FR2's (unit 100 of ref/fr2). `get_3d_scene_cameras_covering_point` (0x436840) has 8 of 115 instructions different, only slots: the original has `array_size - 1`,
`camera_id & 0xf00` and `& 0xff` before `point`, ours `point` first.
- The order comes from the list sorted by reference count. A model of it says that two more temps in the coverage mesh lookup give the original's order, and compiling agrees:
  `scene->cameras[count].id.number == camera_id >> 16` with `coverage_meshes[(unsigned short)((OBJECT_3D_ID_BITS *)&id)->number]` has every slot right and one
  instruction too many (`and eax, 0xffff`; `cwde` with a `short`). `~~(id >> 16)` has the slots too (two `not`s too many). Wanted: a spelling with those temps and no code.
- Ruled out: about 90,000 older variants (see git), 16 spellings of an id's number on both sides of the test and in the lookup, all combinations; address arithmetic that adds 0; locals for the
  camera, record, id, index, mesh and result at every block level; the validity test's spellings.

## update_net_game_list (0x4cecb0, src/fr3/source/ui/ui_scrns/ui_ntgli.c): one register, 4 instructions

The counter of the loop that clears the ten lines is in EDX, ours is in ECX; everything else is identical (17 of the
file's 18 functions match). cgtrace.py: the loop's temp (savings 122) is given its register after `session` (142), which
has taken ECX, and the allocator reuses it. `--solve` reaches 0 in two moves but finds no single change of the creation
order that does it. Ruled out (about 17,000 variants): declaration orders, a counter of its own for each loop, `do`,
`while` and pointer loops, six spellings of the minimum, `else` for the early return, a `next` local, block-scoped
objects, and a dead statement or an empty check on every variable at every place, alone and in pairs.

## ui_car.c `set_car_model_livery` (0x4abe70, 8 of 42 instructions)

Registers only: the original keeps `instance` in ESI and `id` in ECX (ours the other way round) and loads `body` for the error message into EAX (ours EDX).
`cgtrace.py --solve` gets 0 by moving `instance` in front of `id`, both with savings 5. About 7,000 variants: `id` as a local, written out or both, `name`
and `body` locals, `void *` parameters, the `if` in all four shapes, dead statements at every place. Best is 3: a dead `livery_id = id;` before the lookup
turns ESI and ECX round, and leaves EAX/EDX. `set_car_livery` in cr_creat.c, the same code for a car entity, matches as written there.

## ui_track.c (object 311): two functions open, differing instructions by objdis.py (Dec 23 2026)

ui_troph.c is at 0 everywhere.

- `show_tracks` 0x4c4f00: 19. Not an ordering problem (cgtrace stops at 13); `else old_track = 0` is out of line in the original.
- `show_track_high_scores` 0x4c58e0: 23. A savings tie: `car_group` needs one more reference.

## get_2d_distance_and_intercept_of_point_and_line (0x4298e0, src/modules5/maths/vector.c): 15 instructions without slots

The original keeps two stores nothing reads (y at -44, w at -38; x is at -48, z at -3c, `result_x` between them, so these are four floats and no VECTOR). The unused slot (-54) is a float
that only passes through the FPU: `angle = (float)atan2(dx, dz); get_sin_cos_pair(-angle, ...)`.
x, y, z, w are used once more in a branch the compiler drops late. `if (distance < 0) { intercept->x = x; ... }` (a pointer or unsigned value, never below 0) in the branches gives **all 223
instructions**, only slots differ (best 14 variables wrong). Not in the source: it is a stand-in, no such test is known. Any test of the values themselves leaves its compare behind
(`test [y], 0x7fffffff`, `fcomp`). By the reference counts (RoughSortTemps) the dropped code uses y and w about three times, x and z once, and dw twice more than ours.
Ruled out: `volatile`, `*(&x)`, `(void)&x`, pointers to them, empty `if`s, plain dead assignments, constant conditions, code after the return, loops and switches on a constant.

## trackele.c (object 140, src/modules5/track/trackele.c): 9/11

- `get_3d_ground_elevation` (0x4676f0): 29 of 473 instructions, slots and two registers (`x_step`, `z_step` swapped). `cgtrace.py --solve` gives 0 with another order of the
  stack temps, but no single change does. The offline model (validated) finds no order of the declarations better than 6 pairs in the wrong order in a million tries, so a
  temp or a scope is missing.
- `get_3d_ground_last_elevation_vertex_colour` (0x466f60): the right instructions, slots and some registers wrong. `vertex_colour` has to come after `blue`, `green` and `red`.

## bh_game.c `func_4eab80` (0x4eab80, src/fr3/source/entity/people/driver/ai/behave/bh_game.c): 13 of 166 instructions, slots only

The other ten functions match. In `follow_car_ahead` the body of the dropped `if (max_offset > limit)` is a guess: the exe keeps only its compare.

The best variant has 3 variables in the wrong slot (2 pairs): the speed clamp written as `if`/`else`, and `vertex = vertex_behind;` as the dropped line.
The compiler sorts the variables by number of uses twice, the second time without the dropped code. `vertex` has two uses there; with a third, the slot
model gives the original's order. Ruled out with the model: about 130 forms of the dropped line with the 7 best spellings, pairs of 17 spellings and 597
of 1,010 triples of 26. Of 4,188 variants with one more statement using `vertex`, about 850 were traced and none keeps a third use. The model's other
solution is one more 8-byte temporary, created last (deceleration part, `max_offset = CLAMP(...) - 10.0f; max_offset /= 20.0f;`): 45 forms, none right.

## model.c (object 520, \fr3\source\model\model.c, 0x50b3f0-0x51378d): work in progress (Dec 24 2026)

All 82 functions are written; 68 have no differing instruction by objdis.py (jump targets and relocations not checked yet). match.py's own
score for the file is low because functions of the wrong length shift everything behind them. Differing instructions, stack slots included:

| Address | Function | Differs |
| --- | --- | --- |
| `0x50d160` | update_super_start | 49 of 440 |
| `0x50d7a0` | model_input_system | 104 of 479 |
| `0x50e450` | model_clutch_system | 45 of 259 |
| `0x50ebb0` | model_suspension_system | 128 of 479 |
| `0x50f370` | model_anti_roll_and_dive_system | 13 of 154 |
| `0x50f590` | model_steering_input_system | 81 of 401 |
| `0x510440` | model_tyre_contact_patch | 3 of 47 |
| `0x5104e0` | model_tyre_system | 124 of 559 |
| `0x510ee0` | model_traction_system | 61 of 428 |
| `0x511500` | model_aerodynamics_system | 24 of 286 |
| `0x511de0` | model_calculate_wheel_spacing | 8 of 33 |
| `0x511fb0` | update_car_model_grip | 3 of 192 |
| `0x512b80` | set_body_mounting_angle | 49 of 142 |
| `0x513000` | model_update_force_feedback | 63 of 398 |

- Only stack slots left: 50cb80, 50d160, 50d7a0, 50e450, 50e780, 50ebb0, 50f370 (2 pairs), 510140 (1 pair), 510ee0, 511500, 513000.
- 50f590 (steering input): solved except the slots. The squared heading is added to `t_value` (`t_value += heading;`), and the first index is clamped with a full `CLAMP`. The clamp alone looked worse,
  because it tips a register tie at the top of the function; the joint climb over spellings, scope and declaration order settled both.
- 5104e0 (tyre system): all instructions are right, only slots left. `average_drag` collects both halves (`average_drag = front; average_drag += rear; drag_value = -average_drag;`) before the `fabs` lines, the rpm step has its own local, the
  last test is a `switch`, and in the `default:` case **one pointer variable is used twice**, for wheel 0 and then for wheel 2 (EDX loaded twice, each time read at once; two variables take two registers). `ref/model-search/top_5104e0.c` has better slots.
- 50fdb0 (differential, solved): `shift = data_594b00 * sign * diff;` in the first `case 2` as in its twin (written out twice it made the frame 4 bytes too large). For the slots `cat.py` said that one variable, the second clamp's result, needs one more
  reference: two statements without effect on it after its last use (`result_21 = diff;` twice) gave that. What the original really had there is unknown. `noop.py` / `noopc.py <secs> <address>...` search for such statements.
- 510440: ours keeps the constant 2 in EDI; 504 spellings, none without it.
- 511fb0: only the frame is wrong (4 bytes too large). The grip factor is written inside each `case`. The last store's address is a savings tie (cgtrace solves it by order alone): two uses of a
  local `delta` break it, but its first use costs a slot the original doesn't have. Without that use 6 instructions differ; 80,000 variants have nothing that does both.
- `ref/model-search/clm.py` climbs over declaration order, scope, split initialisers and spellings together. When every seed stops at the same score the spelling is wrong, not the
  order: `cgtrace.py --solve` then shows which variable needs more or fewer uses (50c4e0: `rpm = a; rpm *= speed; rpm *= 60.0f;`).
- 510140 (brakes, solved): two ranks were wrong. `tyre` was used in one block only (cgtemps usage flag 149, 150 = several blocks), and those sort into another group. `if (!tyre) sign = 0.0f;`, with `sign` set again before it is
  read, gives no code but makes `tyre` live across a block edge (an *empty* body doesn't). `axle_index` had too many references: a second variable `axle` holds the value for the test. Order alone, 39,000 variants, had failed.
- 512b80: the two scales (`span * 0.5f`, `-0.5f * span`) share one slot in the original. 1,000 forms (named, unnamed, one variable for both, block-scoped) give a frame 4 bytes too large or other code. Another 3,240 (both sums' order, `result` or plain returns) neither.
- 510440: `wheel_loop <= 1 ? 1 : 2` gives everything but the compare (`jle` against 1 instead of `jl` against 2); every spelling with a 2 on both sides shares it in EDI, whatever its type.
- **The globals of the car being updated (0x8f2570-0x8f260f) are one struct**, `current_model`: their order in memory is a plain sequence that no names give by hash. As separate globals 50d160 had
  2 wrong instructions, now only slots. After the change a function tuned to the old globals needs a new climb (50fae0: back to 0 in seconds; 50e780: from 98 to slots only). 0x8f2598 and 0x8f25a8 are unknown members.
- 50f370: the two loops' wheel pointers share two slots in the original, in swapped roles. 30,000 mixes of named and written-out pointers give either 2 wrong pairs or a frame 8 bytes too large.
- 511de0: the original has a named local's stack frame *and* `fld`/`fstp` for the copy; `x + 0.0f` gives the `fld`, a local the frame, 7,000 combinations never both. 510440: right except that the constant 2 is
  shared with `wheel_loop < 2`; a `short` axle avoids it but adds a `cwde`.
- `ref/model-search/autoc.py <address> <seconds> [-b]` makes the spelling choices for clm.py from the statements themselves.
- The part pointers of `CAR_STATE` (0x290-0x2b4) need checking: `model_aerodynamics_system` reads the one named `control` (0x2a0) as the car body.
- **Stack slots can be computed without compiling** (checked against real compiles, Dec 24 2026). The compiler runs `RoughSortTemps` two or three times (`cgtemps.shell_sort`, key: constant, no conflict, -savings).
  The first list ends with the named locals in reverse declaration order, each later pass starts from the previous result with the new temps in front, and a last sort by size gives the order in which slots are
  handed out. So the slots follow from declaration order, scopes, the number of temps and their reference counts. `ref/model-search`: `fit.py` (one traced compile per spelling, then thousands of orders and scopes offline),
  `af.py` (evolves spellings, each fitted that way; `BASE=1` continues from its last result), `wi.py` (which temp too many or too few would give the original's slots).
  A slot that no instruction uses has to be predicted as well: without it the simulation said 0 where the compile had one wrong slot.
- 50dfd0 (fuelling, solved that way): `result_30`, a named result for the last clamp, and the outer `?:` of two clamps as `if`/`else`. 50cb80 (solved): the player index goes through a local.
- `cgtemps.trace` lost a breakpoint when a single step ended on another one, so in a file with several variants only the first had its unsorted list (fixed Dec 24 2026).
- More of these tools: `rank.py` (rank, usage flag, our and the original's slot of every variable), `cat.py` (which variables have to rank elsewhere to give the original's slots: run it first, it says what to change in the source),
  `ins.py` (dead tests at every statement). `FR3SRC=<path>` makes them work on another file. For 50f370 `cat.py` wants `wheel` and `wheels` of the second loop to be used in several blocks (10 -> 4); one variable for both loops isn't it.
- **The frame offset was guessed until Dec 24 2026** (`cgtrace.frame`), one or two slots wrong for 50dfd0, 50e450, 50e780, 50d000 and 511fb0, so `--solve`, `ord.py` and the slot searches aimed at wrong slots there. It is now read from
  the epilogue's pops. Any function given up on because of slots alone, in any file, is worth one more run.
- 50e780 (gearbox, solved with that): `disengaged_gearbox_resistance = (float)fabs(*clutch_rpm * resistance);` in one statement gives the slots, then `many.py` (every near-perfect layout compiled) found an order that keeps the registers too.
- The slot climb is in C now (`slotc.c`, gcc, `gcc -O3 -march=native -shared -static-libgcc -o slotc.dll slotc.c`): 100,000 layouts a second, declaration order and scope annealed together. `afc.py <secs> <workers> <address>...` does spellings, layouts and
  `many.py` in one go; `NEWL=1` also gives every subexpression a local of its own. `ord.py` counts missing locals: one more in 511500 (22 -> 7 wrong places) and 513000 (13 -> 9), three or four fewer in 510ee0.
- 50f370: a test that makes `wheel` or `wheels` of the second loop live across blocks only makes the frame 4 bytes larger, so one variable fewer has to go with it.
- Variables used in one block only (usage flag 149, structs too) are sorted by their *internal number*, highest first, and that number follows the declaration order; everything else by references. `fit.py` predicts most random layouts exactly since it
  does that (Dec 24 2026). `loop.py <minutes> <workers> <address>...` runs all of it unattended and keeps the best version of each function in `top_<address>.c`; those have helper locals called `part_N` and aren't merged until they reach 0.
- 511500: `offset_difference` and `value` together have one reference too many (`cat.py`: 13 -> 7 without it); some 1,000 forms of those lines don't give it. 50e450: `force` needs a real fifth use, `force = (...) * (...); force *= 10.0f;`, with `disengaged_rpm` used once more to break the EBX/ECX tie; `delta_time` and `inertia` as locals: 5 slots left, the temps of the three `MIN`s.
- 50f370: `wheel` and `wheels` want the same original slot, so no declaration order can work for the present set of variables (`floor.py`).
- 512b80, 511fb0: a test with a dead or an empty body at any statement doesn't change the frame (353 and 879 variants).

## 3dsubobj.c: initialise_scene_bounding_sub_objects (0x43bb70), 6 of 356 instructions, stack slots only (Dec 24 2026)

Three temps of the `MIN` expressions sit in each other's slots (a 3-cycle; +0x18f, +0x192, +0x1b4, +0x1b7, +0x21f, +0x222). FR2's locals plus one sum per corner (`corner0`-`corner7`), `sub_object`, `id`, `first_id` and `loop` gave the best version;
FR2's MIPS code confirms the `double` products and the sum per corner. Ruled out: FR2's nine locals alone (at best 8 entries misplaced in the slot model), `MAX`/sum/square spellings, empty `if`s, dead assignments, 242 `if`s with a dead body, more locals,
1,114 statements without effect and some 52,000 combinations of them with declaration swaps. Scripts in `ref/subobj-search`. Probably something structural is missing, not a reference count.
