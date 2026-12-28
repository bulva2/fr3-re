# Matching guide: working on an open function

How one agent session worked on Dec 24 2026, written down for the next one. The scripts named here are in tools/climb. Rules, compiler facts and the long list of
lessons are in matching-lessons.md and aren't repeated here. Claims marked *not proven* are suspicions.

## Checklist

1. `python tools/objdis.py <file>`: the numbers in the notes may be old. Then read the function's section in docs/nonmatching.md.
2. Find a finished twin (same kind of screen, same template) and FR2's locals in `ref/fr2`. Copy the twin's shape first.
3. Look at the kind of difference: other instructions, only registers, only `[ebp-x]` slots, or blocks in another order.
4. Other instructions or registers: write a generator that varies the **whole shape** of the function (section 1, step 4).
5. Only slots, or nearly: climb **from the best version** in small steps (`grun.py` with `NEAR=1`), not from random orders.
6. Climb stuck on the same score in all four workers: change what the function contains (a reused variable, a named
   intermediate value, an initialiser), not the order of what is there.
7. A variant with 0: read it, take out everything odd piece by piece, and climb again after each removal.
8. `NO_CSV=1 python tools/match.py <file> -v` on the whole file. Only its OK counts.
9. A statement without effect is a clue, not a solution: see docs/uncertain-matches.md. Always say so in the report.

## 1. Order of work

1. **Measure and read.** objdis.py with the address, original next to ours. Before any search, ask of each `!` line what
   the original needs: a value kept in a register, a variable living longer, an address computed earlier, a call argument.
2. **Look for a reason in the source.** Twin, FR2's list of locals, callee. In mb_intrp.c the original loads the divisor first, and FR2
   has a local `delta_vertex_distance`: naming it fixed that place at once.
3. **Small probe** (50 to 2,000 variants, seconds): one question at a time, e.g. "what does each spelling of the sign bit
   compile to" (viewport.c), or "does an empty `if` at any place change anything".
4. **Random whole shapes** (6,000 to 20,000 variants, one or two minutes) for wrong registers. One Python function builds the
   text from independent choices: `if/else` or early return, loop form, which variable is reused, locals or not, statement order,
   declaration order. Every choice must keep the meaning. This is where most of the solved cases came from.
5. **Read the best variant's remaining differences** (`sw.py`) after every round and add choices for exactly those.
6. **Climb** over declaration order, scope and spellings once the instructions are right or nearly right.
7. **Clean up**, apply, match.py on the whole file.

When I stop: after about four different ideas (not four seeds), or when all workers end on the same score twice with new
choices added. Going on to another function and coming back was better than a fifth run of the same kind.

## 2. Solved functions

Only what this session did itself. "Differences" are instructions by objdis.py. Variant counts are rounded.

| Function | Symptom | Change | Found by | Variants |
|---|---|---|---|---|
| ui_ntgli.c `update_net_game_list` | 4, a loop counter in ECX instead of EDX | `if (search) ... else ...` instead of the early return, **together with** another declaration order (each alone fails) | random shapes | 9,000; clean form 72 |
| unlock.c `unlock_all_rewards` | 8, registers around a `switch` | `int first = 0;` although every case sets it | random shapes gave a reused variable plus an extra store; cleaning up led to the initialiser | 12,000, then 11,000 |
| viewport.c `get_ui_viewport_outcode` | 9, one register too few | four named ints with the floats' bits, each changed in place, pairs ORed last | probe of spellings, random shapes (3 left), then random order of the steps | 40,000 |
| replay.c `record_model_user_inputs` | 12 of 564 | initialisers split from the declarations, `flag_11` at function scope | `grun.py`: 12 to only 2 slots; then `NEAR=1`: 0 | 5,000, then 520 |
| ui_track.c `show_track_high_scores` | 23, a register tie | `track_highscores` and `group_name` as named locals | read the diff (the address is built in other steps), `grun.py` with 18 spellings | 12,000 without them, 520 with |
| ui_track.c `show_tracks` | 19, a pointer kept in a stack slot | two variables cleared before the first calls | reading, after 23,000 random shapes had failed | few |
| spline.c `get_1d_float...` (uncertain) | 4, order of two products | `(float)((double)p2 * weights.x)` | probe: 24 x 24 spellings of the two products | 1,900 |
| ui_gmopt.c `game_options_highlighted_function` (uncertain) | 9, EAX instead of EDX | a test whose body is dropped | `tie.py`, generated changes | 500 |
| scrltext.c `draw_ui_scrolling_text` (uncertain) | slots only | two float initialisers replace a dropped test found before this session | `inits.py`, then `grun.py` | 5,500, then 740 |
| mb_intrp.c `update_mobile_...` (uncertain) | 36: registers, slots, order of the division | `delta_vertex_distance`; `prev_vertex + 1` written out; `interpolant` reused for the old value; two initialisers | six climbs in a row, each from the last best, with new choices for what was left | about 300,000, the last two climbs only 2,700 and 3,400 |

**Not mine, or I have no record of how they were found:** competit.c, tga.c, slerp.c and the first version of scrltext.c. They were done
before this session. What is known about them is in matching-lessons.md and in docs/nonmatching.md ("Solved, and how").

What these have in common: earlier notes had 7,000 to 60,000 failed variants for several of them. Those searches changed one spelling or
the declaration order of a **fixed** shape. The solutions needed two changes at once, or another variable. That is the main difference in method.

## 2b. Night of Dec 24 2026 (3dpartr.c, partemit.c, 3dobjvb.c, project.c)

- **`jae X; jmp <end of loop>` in front of a block:** the source writes `p = p->succ; continue;` at each early exit of a `while` loop, there is no `for` step (3dpartr.c, 18,081 to 6,861).
- **Expressions written out at every vertex instead of locals** for a quad's corners (5,856 to 843). Array elements are read through the array each time (`last_inserted[blend]->position.z`), not through a pointer.
- **Savings in cgtrace.py: a real reference is worth about 400 points in a loop.** Measure the variants' savings to see which spelling moves a register.
- **One member of a vector as a `float` of its own** (partemit.c: `gravity` next to the `change` vector): the FPU order was right at once, 1,500 whole spellings in one run after days of single changes.
- **Reverse the main `if`/`else` before anything else** when one branch has all the wrong registers (partemit.c `update_particles`).
- **Two or three spellings that are each worse alone can be right together** (3dpartr.c: `current = last_inserted[blend];` inside the `if` plus another order of the colour's `|`). Sample combinations, then climb from the 30 best.
- **An ignored call result that the twin branch assigns** (`x = f(...)` in both): one more entry, no code (3dobjvb.c). List each single change's *set of wrong slots*; climb from the one that moves slots without changing an instruction.
- **Two swapped slots can depend on temps far away from the variables:** two `int` locals for a call's `&` arguments did it in project.c. Add or drop one entry at every place offline, then look which statement creates the temps there.
- **A constant store the compiler drops as redundant still moves the scratch register by one step** (ui_funcs.c `get_ui_object_text_area`): every `case` set both directions, also to the value they had already.
- A float slot that comes too early for a named local is a compiler temp: `end_x = f() + g();` in one sum, without a local per call. It replaced a dead `x *= 1.0f;`.
- **One effect file is a template for its siblings** (snowdraw.c from 3dpartr.c): a rotation that is always 0 (`sine = 0; cosine = size;`) with `x - cosine - sine` written out at every vertex, and `depth * multiplier + (float)depth_add`.
- **Force the allocator's order inside the compiler, one value at a time** (`cgtrace.Target.compile` with `('conflicts', pass, from, to)`): the one move that improves most names the variable whose references are wrong. Then try whole spellings around it (bh_prcv.c `initialise_gap_data`: a counter of its own for the third loop, the failure block written in both branches).
- **Variables used in two blocks come first in the slot order, sorted by savings, single-block ones after them** (car.c): a slot too late can mean a missing block boundary between the assignment and the use.
- **A generator of whole shapes with a climb that mutates all its choices** (branch nesting, where a flag is cleared, one body per `||` operand, statement order) took bh_prcv.c `calculate_gap_values` from 101 to 0 in two runs of 80 s.
- **Vector steps as one comma statement with the scale written inline as the macro's argument** (`VECTOR_SCALE_ADD(r, normal, width * 0.5f, centre)`, model.c `set_body_mounting_angle`): signs are a frame one float too large and swapped component slots.
- Splitting `T x = expr;` into declaration and assignment, spread over function and block scope, fixed the last slots of bh_prcv.c `calculate_preliminary_obstacles`.
- `fld1; fmulp` on a reciprocal: a division by the same value written out several times (`u / n`, `v / n`, `1.0f / n`). `mov esi, 6; lea [esi*4+esi]` for a constant table index: a local set in every `case` (effwrap.c).
- **Two unnatural spellings can compensate each other** (leafdraw.c `func_471010`, 529 instructions, open for a day): a missing `w` of one corner made up for a fade in two statements. With all four corners whole and `alpha = x * 255.0f * MIN(1.0f, age * 1.6f);` in one statement the slots could be solved. When every instruction is right and no order gives the slots, undo the odd-looking parts *in pairs*.
- **Slot model for functions with `VECTOR` locals:** parts of the same variable compare by offset, the larger one first (OW x86temps.c `TempAllocBefore`); the comparison is not transitive, so one entry more or fewer in the list can exchange two far slots. Parts are listed in the order the statements first use them.
- **A pointer that already exists is reused** (3dshadow.c `draw_shadow_geometry`, 477 instructions, all right, only slots wrong): `light_direction = &light;` and then `light_direction->x`, with the *parameter* reused, creates one unnamed address temp and no code. A new `VECTOR *row` creates the temp *and* a named variable and stops at 7 wrong slots.
- **Ask the model what is missing, not which order:** insert one unnamed entry at each place of the first list and solve. If one place gives 0, read what the neighbours are: the highest ids are the address-of temps (`&light`, `&matrix`), then the constants hoisted out of loops. Then try only the spellings that create that kind of temp (18 spellings, 40 seconds, after hours of declaration orders).
- Argument types of callees (`int` against `unsigned long`) don't change the hoisted loop constants (all 16 combinations tried).
- **Loops repeated several times: write them as one template and vary the template** (screens.c `func_4171d0`, six cube faces, 705 instructions, one variable in the wrong slot): a spelling changed in *all* copies at once was the answer, `255.0f * (0.5f + 0.5f * x)` instead of `(x * 0.5f + 0.5f) * 255.0f`: same code, other temps. Changing single copies had failed.
- **Score displaced variables, not wrong slots:** the number of slots minus the longest ascending run. One misplaced variable shifts 33 others by 4 and looks like 34 errors.
- Small float slots always written in pairs were arrays (`half_size[2]`, `scale[2]`; screens.c 0x418660, 40 to 0). A parameter kept in EBX until a later call is that call's third argument.
- **A clamp's argument written out in the macro** (model.c 0x511500, one swapped slot pair for an hour and 7,000 variants): `effect *= CLAMP(1.0f - x / 2.0f, 0.0f, 1.0f);`, not `limit = 1.0f - ..; CLAMP(limit, ..)`. When a stand-in struct or an odd local is needed to get slots right, first undo all named intermediate values.
- Colours: unpacked as integers into the vector (`*(int *)&v.x = c & 0xff`), converted in place, packed with `|`.
- A search can "improve" by reading a local before it is set: reject such variants (ref/wip/evo.py `early`).

- **bh_highl.c** (17 functions, Dec 25 2026). The slots of a run of clamps: find *which one* temp is in the wrong place, and write only that one as `if`/`else` into a named local (`factor = ...; return_to_line_factor = factor;`),
  the others stay macros (`behave_return_to_racing_line`: 20 wrong slots, 10, 5, 1, 0). A variable used for three successive values can be three variables; that was the first half of it.
- `CONST != x` against `x != CONST` decided a pointer sum's registers and the slots of `behave_handbrake_turn_around`. A clamp's result goes through a local of its own before it's stored in a member.
- Registers right only for some declaration orders: sample random orders first, keep those with 0 differing instructions, and fit the slots from each of them (the slot model knows nothing about registers).
- All functions right but the constants shifted: dump the bytes in between. Here they were an error string that no code uses, from a `switch` the compiler could prove unreachable; FR2's locals said in which function it was.

- **phy_dbg.c, 3dr_ffp1.c, 3dr_ffp2.c** (44 functions). One pair of slots left that no declaration order moves: a set of locals is missing (`fp1`/`fp2` for one `fp`; a pointer pair for each of four equal loops). A new form has to be
  searched again before it's judged: `fp1`/`fp2` was 16 instructions worse on its first compile. `parameter = &x; f(parameter);` adds an address temp; done twice it survives until the last sort. Twin files (ffp1/ffp2) share their solutions.

- **ghost.c** (6 functions). A second loop with its own counter, a member's address in a pointer local (`position = &raw->viewpoint.position;`, visible as one `lea` far above its uses), then declaration order. The last bit of a folded constant:
  calculate every spelling in floats and doubles first (`x / (TWO_PI * 0.35f)` with `TWO_PI` a float, not `(float)(2.0 * PI * 0.35f)`).
- cr_updt.c: a store that reloads its pointer at the end of both branches (`mov edx,[control]` again) stood once behind the `if`/`else`. A function 200 instructions "off" had a wrong size in functions.csv: look for the first zero padding behind it.

- **3dr_vps1.c, 3dr_vps2.c** (28 functions). A matrix setup macro written out in both branches of an `if`/`else` fixed eleven functions. After a search that needed odd locals, put the plain spelling back but keep the declaration order it found
  (0x45c3d0: 17 differing instructions to 0).
- **Scratch registers one step off after a run of flag stores** (d3dcaps.c): `if (!x.a) { x.b = x.a; x.c = x.a; }` gives the same `mov` of a zero register as `= 0`, but one step less.
- **Ties between equal savings can depend on which globals are one struct** (d3dcaps.c `check_d3d_formats`, 11 differing instructions to 0): try every way to cut neighbouring globals into structs, with `extern` declarations inside the function (searchsrc.py ignores the addresses), crossed with one local more. `setge al; and eax, 0xff` is a comparison cast to `unsigned char`.
- **`mov edx,[base]; add edx,eax` with the offset in its own registers** (playmov.c, three of five open functions at once): `source = base; source += offset;` in two steps, and the steps can differ between twin blocks (`source += pitch[1]; source += pitch[1] * height[1] * 2;`). Vertices: the pointers to the next vertex were set after all four vertices, not with each one. Search the order of the fields with the slots masked first, then the declaration order.
- **A run of stores to `x[n]` with every register off:** try `n++` before the last stores, which then use `x[n - 1]` (vshader.c `create_vertex_declaration`, 17 to 0). A search script must find the lines it moves by their content, not by position.
- **Only slots wrong and every spelling stops at the same score: search which values share a variable** (cr_ai.c, 0x4e15a0 and 0x4e0d70: a minimum reused for the second range, a result put back into an earlier local). Try 16 to 60 declaration orders before rejecting a shape, and start each climb again from random orders.
- **Only one or two slots wrong and no declaration order helps: compare which slots stay *empty*** (boosteff.c `initialise_boost_ray`, after 200,000 climbed variants). Locals that only live on the FPU still get a slot, and they stand at the end of the compiler's list, so the declaration order can't move them past the others; only the number of locals and hidden temps can. Compile many spellings once each, keep those that leave the original's slots empty, then search declaration orders for these alone. There the missing locals were `sum` and `length` (`sum = x * x + y * y; length = (float)sqrt(sum); inverse_length = 1.0f / length;`). For a float leaf function with `[esp + x]` slots, slot masks for `[ebp-x]` don't apply.

## 3. Tools

All with `$env:NO_CSV=1` and `$env:PYTHON_CPU_COUNT=4`; the ref scripts also read `W` (workers).

- `python tools/objdis.py <file> <0xaddr>`: always first. It doesn't check relocation targets or jump targets.
- `python tools/climb/autotool.py <file> <addr> <secs>`: only slots wrong. It checks its own slot model first and says STOPPED when that is
  wrong: that happened on streak.c, spark.c and mb_intrp.c, so for me it solved nothing.
- `python tools/climb/tie.py <addr> <base file> <secs>` (`FR3SRC=<file>`): generated single changes with slots ignored. Solved ui_gmopt.c, nothing
  on four others. Its changes are mostly dead statements, so its result is usually a clue only.
- `python tools/climb/limits.py <file> <addr> <secs>` (`NAMES=1`): named locals for limits. One try, no result (ui_gmopt.c).
- `tools/climb/clm.py`: the climber behind my scripts. Its random restarts are weak on long functions: two of four seeds on replay.c stayed above 12,000 points.
- `python tools/cgtrace.py <file> <0xaddr>` (`--ir`): which value got which register and why, where blocks end. Good for a question, slow as a search.

Tested after the move (Dec 24 2026), each on the unsolved version of a function solved before: limits.py (clutch, 6 s), grun.py (ui_track.c, 520 variants; replay.c with `NEAR=1`, 1,360),
autotool.py and dropif.py (scrltext.c), tie.py (ui_gmopt.c). **autotool.py, dropif.py and tie.py often reach 0 with a test or statement that does nothing:** then look for
the natural source, or mark it as uncertain. autotool.py works when its self-check says that the orders are predicted; it stops otherwise.

Results go to `ref/climb/` (not in git). `FR3SRC` must be the source file, with forward slashes. A base file has a comment as its first line, then the function.

| Script | Use |
|---|---|
| `bd.py <file> <addr> <out>` | writes the function's present text to a base file |
| `grun.py <file> <addr> <secs> <base or -> <choices.py or none.py>` | climb over declarations, scopes, spellings. `NEAR=1` starts every worker near the base, `NOAUTO=1` leaves out generated spellings, `ZERO=1` (with `NEAR=1`) also tries initialisers. Result: `ref/climb/best_<addr>.c` |
| `clml.py` | the `NEAR` and `ZERO` steps for grun.py |
| `h.py` | `setup(file)`, `go(addr, {label: text})` compiles and ranks variants, `show(addr, text)` prints the differences. The base of every generator |
| `sw.py <file> <addr> <base>` | differing instructions and slots of a saved variant |
| `example_choices.py`, `example_random.py` | a choices file for grun.py (ui_track.c), a generator of whole shapes built on h.py (ui_ntgli.c) |
| `ap3.py <file> <addr> <base>` | puts a base file into src/ (CRLF) |
| `dropif.py <file> <addr> <secs>` | tests whose body the compiler drops, at every place; a clue, not a solution |

Example that works: `$env:FR3SRC='src/unnamed/replay.c'; $env:NEAR=1; python tools/climb/grun.py src/unnamed/replay.c 524930 60 - tools/climb/none.py`

Scores: 200 per differing instruction, below that only slots. 9999 means it didn't compile. When everything is 9999, a prototype is missing in front of the function: `go(..., pre='...')`.

## 4. What did not work

- **ui_car.c `set_car_model_livery`**: 40,000 variants of the function, while the mistake was the return type in our extern of a callee. Compare the externs with the
  definitions first.
- **ob_updt.c `update_obstacle_entity_fn`** (6): 2 with a dead test on `track_object->instance`. Reading `raw->track_object` again puts it in EBX but adds a load.
- **streak.c `draw_streaks`** (one slot): 300 spellings of the two conversions, no effect as long as three vectors were `VECTOR`s (solved Dec 27 2026, see matching-lessons.md). **spark.c**: only autotool.py (solved Dec 28 2026, see matching-lessons.md).
- **ui_track.c `show_tracks`**: 23,000 random shapes failed. It was solved by asking why the original has no register for `track`: it is set before the first calls, so it lives across them.
- **mb_intrp.c cost the most time.** Three climbs stopped at the same five wrong slots while I only added spellings. Reusing a variable got past it.
- Counting statements to move the 75-instruction edge with dead assignments (ui_gmopt.c, 630 variants): they are removed too early to count.
- The first uncertain versions went into src/ as solved, and one extra store in unlock.c wasn't reported until asked. Report such things with the result.

## 5. Not proven

- That initialisers like `float x = 0.0f;` are really the original's. They match, but in scrltext.c several pairs do. A match found this way is weak evidence.
- That starting near the best version is always better. It was on replay.c and mb_intrp.c; on streak.c it changed nothing.
- That the "whole shape" generators work on long functions. Most successes had fewer than 100 instructions; the longer ones were solved by climbing.

## Starting a new file

1. `python tools/allsyms.py` writes ref/allsyms.csv with every name match.py knows; `python tools/cdis.py <address> <number of functions>` then prints a short disassembly with those names, the strings and the floats.
2. Write the whole file from it, with FR2's names. Compile once and count the differences of each function (objdis.py) before changing anything.
3. `tools/bssnames.py` calculates the hash that orders globals: choose names whose hashes ascend in the order of the addresses.
4. When the file is done, rename its functions in all callers, then run the full match.py.

## Globals decide registers (dirdraw.c, Dec 26 2026)

- **Every register-sized global a function names is an entry in the allocator's list**, a struct counts once however many members are used. A wrong grouping of globals therefore swaps registers that no spelling of the function
  can repair. dirdraw.c's settings behind the present parameters are separate globals (two functions solved by splitting them), the adapter number belongs to a struct with the adapter's name (`application_settings`, appset.h; one solved).
  Test it quickly: replace single globals by members of a made-up struct in a searchsrc variants file and see which one gives 0, then look at the addresses around it.
- A wrong grouping leaves traces in finished files: d3dcaps.c only matched with an odd cast until the struct was right.
- A jump table in front of a small last function, with zeros or an epilogue before it, is a file of its own (mipmaps.c).
- Coordinates written out in full in a macro's arguments moved the 75-instruction block edge to the right place (flip_screen_colour).

## ai_track.c (Dec 26 2026)

- Vector "scale" and "add" were two separate macros, each one comma expression. Four statements each, or all eight parts in one expression, left 18 to 111 instructions wrong in five functions.
- A pointer parameter that loses its register to locals with equal savings: write the last block of assignments in both `if` branches. The compiler merges the copies, but the references count.
- `target = a + b; target = CLAMP(target, ...);` fixed all slots with the natural declaration order; with the sum inside the macro 29,600 variants had failed.
- Spline vertices are `int indices[4]`, not four locals. Tag readers: FR2's `eof` local and the final calculations after the loop.

## hud.c (Dec 26 2026)

- A `je` or `jne` to another copy of the same tail: that early exit has its own copy of the loop step plus `continue`. objdis.py shows 0 for it, so compare the targets of the jumps.
- Several clamps in one function with only their temps swapped: a named local of its own for each, all at function scope; the declaration order then solves the rest.
- One slot pair stuck after 50,000 declaration orders: a pointer moved from its block to function scope gave 0 at once.
- List variables cleared on every pass: `= NULL` before the loop and reset at the end of its body, not declared inside it.
- Seven loops in one function shared one counter. A constant one bit off was a quotient (`1.0f / 1609.0f`).
- The order of the includes never moves the imul/shift edge; one more include does.

## texgraph.c (Dec 26 2026)

- **Eight equal loops with different registers each** (0x421c10): all their variables had the same savings, so the order came from the sort of the whole function's list. One entry more or less anywhere changes
  all of them. `cgtrace.Target(...).trace().created[0]` with `cgtemps.shell_sort` on `-savings` reproduces the order offline; ask it which insertion gives the original's order, then test spellings of the *rest* of the function.
  Here it was `texture_height = texture_width = MAX(texture_width, texture_height);` for `if (w > h) h = w; w = h;` (154 differing instructions to 0).
- **Read the original's stack layout by variable name** (`cgtrace.py`, the slot in brackets): variables grouped over all loops (`x`, `y`, `i`, `line`) are at function scope, those that come loop by loop are in the block.
  Written that way, 217 wrong slots became 47 at once. Helper variables of an `if` block or a loop body (matrices, corner vectors, `tile`) belong in that block.
- Before scoring loops one by one, check that the exe has them in the source's order: the third loop in the code was the seventh in the source.
- A climb needs a pool of different shapes (24, at most two per spelling), not only the best few.

## texfont.c so far (Dec 26 2026; all 16 functions match since Dec 27, see "Ten new files")

- **Two rewordings that each change nothing can solve it together** (load_font: `headers = NULL;` after the free and `else found = 0;`). A swapped slot pair that no single spelling moves: combine 2 to 5 neutral ones at random.
- **The entries of the compiler's stack list can be counted.** `cgtrace.Target(...).trace().unsorted` is the list before the last sort, whose result depends only on the sizes, so inserting or removing entries offline says how many
  are missing and where. One entry comes from every `&local`, every used call result, every struct member that is accessed and every named local.
- **A long block that ends a few steps too early:** the four stores of a vector were one statement (a macro written with commas). `position` in draw_text_function; it replaced an artificial empty `if`.
- **Two constants in each other's registers in a run of stores:** the order of the stores in the exe gave the source's order (length, x axis, y axis), and an independent `text_ptr = text;` belonged right behind them, not after the next call.
- A variable that has both its lives in one slot is one variable; an empty `if` on it adds a reference and changes its rank.

## cr_updt.c `update_car_entity_fn` (Dec 26 2026): only stack slots, solved

- **A vector whose address is never taken may be four `float` locals.** `VECTOR new_position` had 12 differing instructions in 45,000 variants of order, scope and spelling; as `float new_w, new_z, new_y, new_x` (one declaration each, in that order,
  behind the block's vectors) it went to 0 in 25 seconds, with many neighbouring orders at 0 too. A struct adds an entry of its own to the compiler's list and gives its parts other ranks. Try `VECTOR`, `float[4]` and four floats before spellings.
- **Four or eight free floats can reach almost any slot layout**, so a first 0 with scattered declarations proves little. Keep the four together as one block, in x..w or w..x order, and climb over the other declarations.
- The clue came from the slot model (`Fit` in `fit.py`, with `KEEP=1` for the source's scopes): climb over *changes to the ranks* instead of source text and see what all solutions have in common. Here `position` had to rank below `new_position` in every one.
- `autotool.py` stopped (12 of 16 orders predicted), but `fj` from `fit.py` still works on such a function when each result is compiled: 700 spellings with fitted declaration order in 15 seconds.

## db_tyre.c `initialise_tyre_database` (Dec 27 2026): a register tie, solved

- **An `if`/`else` on a tag was a `switch` with `default:` written first.** Same instructions, but the allocator's queue changes, and a loop in a *different* case got its registers right. `case` first and `if (tag == ...)` were 51 instructions off.
  Try it on every two-way test of a call's result before anything else.
- **Tens of thousands of variants can be five.** 856 of 900 variants with the best score had the same allocator queue (`Function.created` in cgtrace.py): count the distinct queues before searching on. The order of the `case`s didn't change the queue at all.
- **`cgtrace.py --solve` only tries near moves in a big function.** Forcing the one suspected move (`('conflicts', 0, from, to)`) gave 0 at once, which proved that nothing else was wrong.
- Any entry added to the queue reshuffled at least 68 ties, so with one tie left the original has the *same* entries: vary the structure (branches, `switch`, scopes), not the number of locals.
- The queue's values that live across blocks come from an earlier sort by weighted reference counts (`mylog.py` prints them). It showed which value was in the wrong place; the fix came from varying the structure of the case that value belongs to.

## db_body.c (Dec 27 2026): three functions, solved

- **A value the original stores and reloads although it's only used once more right away** (`fstp [x]; fsub [x]`) is used in another block too. Watcom keeps a block-local float in an FPU register. Here the later
  use was a test whose body the compiler drops (`get_closest_database_body`); an empty `if (x) { }` wasn't enough, the body had to assign something.
- **A frame 4 bytes too large: count the locals, and take some away.** `scale = 1.0f / height; a = w * scale; b = l * scale;` and `a = w / height; b = l / height;` give the same instructions, because the compiler
  shares the reciprocal itself. The second has one slot less. This had blocked every declaration order before.
- The area block of `initialise_body_database` was the 75-instruction limit: `tag = get_next_file_tag(...)` for the ignored results (as in ss_init.c) moved the block's end, and the statements could go back to x, y, z, w order.
- Its last register tie: one entry more or less at every place in the allocator's queue, forced inside the compiler, showed that one more temp was missing. It was a local for the list's old head (`first_mass`).
- Six pieces of one reused `value` in rotated slots: six locals, one per side (`low_x`, `high_x`, ...).

## netsys.c `func_433980` (Dec 27 2026): two hoisted addresses in each other's slots, solved

- cgtrace.py asked for one more 4-byte name of the struct `packet`. An empty `if` on any 4-byte member creates it without code, but only together with the declaration order (`address` before `packet`) and `data` at function
  scope. 20,000 spellings of either alone had failed.
- The tools in tools/climb cut a function out without a `#define` that stands between two functions, and then report dozens of false differences: put the macro above the first function in the search text.

## Ten new files (Dec 27 2026)

Written in one night by nine agents, each with one object file in a git worktree of its own. 193 of 203 functions match. What follows is from their notes; numbers are theirs.

### Only stack slots wrong: the order that worked

1. **FR2's list of locals first**: names, order and scopes. Missing or merged locals can't be found by moving declarations.
2. **Force the allocator's order inside the compiler** (`cgtrace.Target.compile` with `('conflicts', pass, from, to)`). 0 differences: the code is right and only the list is wrong; stop searching expressions.
3. **Search scopes together with orders**: hoist a local to function scope, merge it with its namesake in a twin block, sink it into the block, split or join its initialiser. Include names that are declared twice (clm.py and fit.py skip them).
4. **Score displaced variables** (length minus the longest ascending run), not wrong slots or instructions. One displaced variable shifts many slots.
5. **Model says impossible?** Insert or remove one or two entries of 1, 4 or 8 bytes at every place of the list, or change single savings. Size and place name the construct: 1 byte = a colour's bytes, an outcode or a constant; 8 bytes = a
   double or a struct; one 4-byte entry nearly anywhere = a missing local; four among the named ones = named arithmetic results.
6. **Then only natural variants**, each compiled for real: FR2's order plus the few open questions. When the shape is right, natural declarations match; a strange order is a sign that it isn't.
7. **Undo the search**: put every changed place back to the plain text while the result stays 0. In load_track 49 of 51 went back.
8. Compare bytes at the end. A slot score misses two stores into exchanged slots.

### Facts about the slot model

- The last sort goes by size (`TempAllocBefore`, OW x86temps.c). Among parts of one variable the larger offset comes first. The byte parts of a negated vector (`xor byte [x+3], 0x80`) appear only in the last pass and move with it. fit.py and
  perm.py don't know the last two rules; with them the predictions were exact (calculate_terrain_look_ahead: 53 to 0 in minutes).
- Ids follow the declaration order and are the last key: a model that moves entries without renumbering predicts wrong orders.
- Variables whose address is taken are sorted among themselves and can be exchanged in a solution without moving anything else.
- Only a later piece of a split variable can share a slot with a temp. A pointer that does was used for something else before.
- Slots that no declaration order moves (values with unique savings, `x = a / b; x = CLAMP(x, ..)`) tell from one normal compile whether a shape can be right at all: 200 shapes a second.
- Scratch registers: breakpoint 0x6947f64b in wccd386.dll (ECX the instruction, EAX the register) lists each one handed out, in the order EDX, ECX, EBX, ESI, EDI, EAX.

### Solved functions

| Function | Symptom | What it was |
|---|---|---|
| line.c `draw_double_line` | 20 slots | everything at function scope, only `dy` and `pixel` in the two format branches; one variable for both signs of dy |
| circle.c `draw_pixel_circle` | 32 slots | the two format halves share x, y, error, pitch, bits and the bounds |
| circle.c `draw_parallelogram_arc` | 69 | vertices at function scope, `(float)` on both `floor()` results |
| texfont.c `load_font` | 41 points, three climbs stuck | all but three locals at function scope |
| texfont.c `create_font` | 33 registers, then slots | a compiled-out error check (block edge), abcA to abcC declared in a block after the pixel loop, five named arithmetic results |
| trackld.c `load_track` (12,573 bytes) | one displaced variable | a climb over scopes, 65 seconds |
| trackld.c `initialise_track_light_flares` | a register tie, 300,000 variants | the test on the member in front of the pointer |
| 3dobjdb.c `func_438970` (7,382 bytes) | 43 to 64 | FR2's locals, order and scopes; a local for the number checked in front of each scene |
| 3dclip.c `insert_hither_specular_vertex` (slots solved Dec 28 2026) | 162 | a named copy of a global pointer |
| carsound.c `create_car_sounds` | 100 | `while` with the step at the early exit too |
| carsound.c `update_car_sounds` | 54 | everything at function scope; `hz_per_rpm` reused (uncertain) |
| physics.c `calculate_centre_of_mass_and_inertia_tensor` | 2 slots | operand order in three lines *after* the loop |
| physics.c `create_rigid_body` | 20 | equal `case` bodies merged against written out |
| phy_coll.c `collision_check_rigid_body_and_obstacle_entities` | 20, 35,000 variants | guarded `do ... while` for all five loops |
| phy_coll.c `collision_check_rigid_body_rigid_body` | 2 registers | `en = test_rb->en;` reused at the end, 400 instructions later |

### Working side by side

- One worktree per file with its own copy of 3rdparty, ref, ghidra/fr3.exe and tools/.venv (`cp -Rc` on macOS takes no space). `NO_CSV=1` for all of them; one full match.py run after the merge writes the lists.
- Headers of its own per file; a shared header only if it must be, followed by a full run. `trackdb.h` must keep its number of typedefs (trackini.c, draw3d.c and trackpt.c depend on it).
- `PYTHON_CPU_COUNT` counts per process: two searches side by side take twice as many cores. A killed search leaves its workers running; stop them by the worktree's path.
- Compile time grows faster than the batch: 12 copies of a 2,440-byte function 0.2 s, 96 copies 5.4 s. Keep batches of long functions at 5 to 24.
- A macro or typedef right in front of a function is lost or doubled in batch compiles: put it at the top of the file.
- "Right in the batch, thousands of bytes wrong in the file" is the `imul`/shift edge. incsweep.py needs a file without other open functions; otherwise list the wrong functions for each include. Files that carry an include only for this:
  trackld.c (`windows.h`), phy_coll.c (`camera.h`).
- tools/climb/fit.py can't build slotc.c with clang. This does: `clang -O3 -shared -fdeclspec -o ref/climb/slotc.dll tools/climb/slotc.c`.

## Only stack slots wrong: what worked on the night of Dec 27 2026 (model.c, 3dclip.c, trackele.c, physics.c, snow.c, streak.c, spark.c)

Fifteen functions, most of them given up before after days of declaration orders. In this order:

1. **Write the plain version first.** FR2's locals with one meaning each, `CLAMP`/`MIN`/`MAX` straight on the variable or member, no `result_N` or `limited_N` helpers, a macro for each whole-vector step. Our decompiled helpers were the mistake in four
   functions of model.c. Don't throw this version out for a few register differences: the declaration order can decide those.
2. **Compare the numbers of uses, not the slots.** The slots come in descending order of the uses the compiler counts for each variable. List the variables in the order of the original's slots with our counts beside them: the one out of line has a use too
   many or too few, and that is a statement to look for. A variable shared by two values has one list entry less in the first sorting pass only (`max_speed` and `max_slip` in `model_update_force_feedback`).
3. **An unused slot in the original is a float (4 bytes) or double (8) that only lives on the FPU:** a named local (`steering_magnitude`, a double).
4. **A `VECTOR` local whose address is never taken** makes the allocator sort once more and moves the float to int temps: plain floats there (streak.c). Where whole vectors are copied or added, macros with commas (snow.c, spark.c).
5. **Then solve order and scopes with an offline model**, and check the model first: predict some 24 random layouts and compile them, all must agree. Test the solver on planted targets of the same size, so you know how long it needs.
   Every local must be movable, also a pointer initialised in its declaration: one fixed `T *p = &x[i];` hid the right form of `add_sparks` (it stopped at 16; movable, 0 in seconds). A score above 0 means wrong shape *or* a missing local.
6. **Don't score with masked slots only:** such a score accepts two variables exchanged. Every slot of ours must map to exactly one of the original's.
7. **Slots right, a register wrong:** the reason can be a block end in another part of the function (`initialise_rigid_body`: three instructions in the first loop, the cause in the sphere case of a `switch`). Move one block end through the *whole* function
   (an empty `if`, or one long comma statement cut at each place) before trying spellings around the wrong instructions.
8. **A 0 from a batch isn't a match.** About 1.5% of the batch results for `update_snow` were wrong in both directions, and the file name in `#line` changes its code. Compile the whole file, then run match.py.
9. **Slots and a register tie at once** (`get_3d_ground_elevation`): compile random declaration orders and split the differing instructions into parts that change independently. Nearly every part hung on one pair of variables with equal savings; solve
   those pairs and the slots together offline. Named variables with equal counts are interchangeable, so search by class and put the names in afterwards.
10. **`imul` or shifts with everything else right** (reward.c): trace the addresses of the constants' temps for each spelling alone (mulwatch.py). Almost only headers and named call results moved them; other locals, split initialisers and turned-round
    comparisons did nothing. Then search whole groups of the effective spellings: hundreds of matches in minutes, after 90,000 random variants without one.
11. **A slot model that is right for the present declaration order can be wrong for others** (`draw_heat_haze`): the pieces of a split variable are created in the order of the declarations. With a fixed order 7 to 19 of 65 values were wrong for
    random orders, and every "no solution" from before had to be thrown away. Check it on random orders first.
12. **Search the pattern, not the names:** locals with equal use counts in every pass exchange slots when their declarations do. Annealing the pattern of counts and assigning the names afterwards found 7 of 8 planted targets, the search by names 3 of 10.
13. **`x < 1.0f` on a float in memory can compile to `cmp reg, 0x3f800000`.** Write the plain comparison before an integer cast: the cast put three entries too many into the list.
14. **Test a solution in the current file, not in the one the search used** (`update_super_start`): it was right in an older model.c and broke 69 functions in the new one, because its extra locals moved another function over the `imul`/shift edge.
15. **What a score of the slot search means has to be measured** (calculate_friction): solve made-up targets of the same list next to the original's. There 0 to 14 meant "the list fits", 25 to 45 "at least one mistake", and with two mistakes repairing one of
    them didn't lower the score, while wrong changes did by luck. So don't climb on such scores and don't believe the best of 300 single changes; sample whole combinations and look for a clear hit.
16. **Members or values with equal counts in every sort are interchangeable:** before looking for a moved entry, try which of them stands in which place (z and w of two vectors in `model_suspension_system`: 7 of 24 ways gave 0).
17. **Some spellings only work in pairs:** a change that gives wrong code can be right together with a second one (calculate_friction, 11 and 5 wrong instructions alone, 0 together). Retry rejected spellings in pairs when only registers were swapped.
18. **`x > 0.0` and `x > 0.0f` differ when `x` has just been calculated** (`fst; fcompp` against a store and `fcomp`), so the original shows which one was written. FR2's stabs give each variable's register, which shows what was limited in place.
19. **Before believing that a form is the original's, give the search false targets:** exchange the original's places of the equal-count temps at random. If those are reached as easily, a 0 only means that the form leaves enough freedom (everything
    named in calculate_friction: 8 of 8 false targets reached). It can still give a match, but no knowledge about the source.
