# Open differences

Functions that match, but whose source is a guess, are in [uncertain-matches.md](uncertain-matches.md).

Every function must end byte-identical. This lists the ones that don't yet, with what has been ruled out, so nobody
repeats it.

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

## Solved, and how (to recognise the pattern next time)

| Function | Symptom | Fix |
| --- | --- | --- |
| wheeleff.c `emit_wheel_smoke` | frame 4 bytes short, 12 slots wrong, tens of thousands of declaration orders | early return `if (!(0.0f < x)) return;` as in its siblings, `strength = alpha * alpha * 96.0f;` (the unused slot) and `variation = PARTICLE_RANDOM * (size * 0.4f); size += variation;`, then the declaration order; `-spin * 3.0f` stays inline |
| physics.c `update_gameplay_physics_modifications` | two slots exchanged (a vector component and a clamp's argument), some 70,000 variants | FR2 has a `speed` local and does the division and the limit on two lines (1857, 1858): `speed = raw->speed; normalised_speed = speed / max; speed_factor = CLAMP(normalised_speed, 0.0f, 1.0f);`, each in a block-scoped local. Then the declaration order had to be found again, because the big vectors move with it |
| 3dsubobj.c `initialise_scene_bounding_sub_objects` | six ternary slots wrong, some 52,000 variants with twelve locals FR2 doesn't have | FR2's locals, order and scopes, and `radius = sqrt(radius); scene->radius = (float)radius;` in two statements, as FR2's line numbers show (458 and 460) |
| event.c `notify_mouse_event` | EBX and EDX swapped in one of five equal loops, thousands of forms of the loops | far away, at the top: `if (control) events = mouse_control_object[index]->events;`, not `control->events` |
| maths/vector.c `get_2d_distance_and_intercept_of_point_and_line` | two stores nothing reads, FPU order, every slot | the rotated point is stored back into its `VECTOR` (`pt.x = result_x; pt.z = result_z;`) before `PTx`/`PTz` are read from it, by a macro that TIR has as an inline function. `pt` and FR2's `displacement` are `VECTOR`s although their slots aren't next to each other |
| zlib trees.c `compress_block` | two pairs of stack slots swapped, open since the start (some 90,000 variants) | stock code, with the test of its trace message left in: `if (isgraph(lc)) { }` behind `send_code(s, lc, ltree)`. Found from FR2's line numbers (tools/mdebug.py: the index of a `$LM` label is the source line): FR2 has more lines than stock zlib in that branch only |
| db_tyre.c `initialise_tyre_database` | one loop with `lea r,[x*4]` where its twin has a scaled index, a register tie decided by the whole function | the *other* case's `if (tag != FILE_TAG_VALUE) ... else` is a `switch` with `default:` first; with flat indexing in both row loops, SOUND_INFO as the last case and `new_element` at function scope |
| ui_ntgli.c `update_net_game_list` | one register, 4 instructions | `if (search) { ... } else ...` instead of the early return, `i` declared before `number` |
| viewport.c `get_ui_viewport_outcode` | 9 instructions | each float's bits in an `unsigned int` of its own, shifted and masked in place |
| replay.c `record_model_user_inputs` | 12 stack slots | declarations separate from the assignments, one flag at function scope, then the declaration order |
| unlock.c `unlock_all_rewards` | registers, 8 instructions | `int first = 0;` in the declaration, although the `switch` sets it in every case |
| leaves.c `reset_leaf_area` | the order of a few stores, 11 instructions, after 5,000 variants | tie.py gave 0 with an empty `if` before the first struct copy, so a block ends there; `cgtrace.py --ir` showed ours one statement longer; the scales 0.9 and 0.25 as named locals add the missing instructions |
| leaves.c `func_46d240` | 187 instructions | the vector steps are macros written with commas, one statement each |
| ui_track.c `show_track_high_scores` | a register tie, 23 instructions | `track_highscores` and `group_name` as named locals |
| ui_track.c `show_tracks` | a pointer in a register that the original keeps in a stack slot, 19 instructions | `selected = 0; track = 0;` before the first calls (both live across them), `old_track` set in both branches |
| slerp.c `slerp_quaternion` | FPU order of the last four sums, 14 instructions | `float scaled[4];` instead of four floats: the original spills them to consecutive slots in x, y, z, w order |
| tga.c `load_tga_file` | ECX/EBX swapped in the inner copy loop, then slots | the palette loop far above has its own counter (`colour`, not `i`); then declaration order and scope searched together |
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
| db_car.c `calculate_power_for_given_top_speed` | two stack slots swapped and the frame 4 bytes short; 40,000 declaration orders and split or merged locals fail | the average load in two statements (`vertical_load = downforce * (1.0f / 9.81f) + car_mass; vertical_load *= 0.25f;`) together with another declaration order, found by `autotool.py` |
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
| frametime.c `get_time_in_milliseconds`, `get_time_in_tenths_of_milliseconds` | 64-bit difference in the wrong 8-byte slot (or sharing one), EBX/ESI swapped, fallback loads `count` before `fild elapsed`; 24 declaration orders and many spellings ruled out | one function-scope `double` reused for the fallback (`time = elapsed * 0.001; ... - time * freq`), and the counter value built in three statements: `time = count - base; time *= counter_tick_period; time *= 1000.0;`. Mechanism (cg temps.c `AllocNewLocal`/`ReUsableStack`): block-local temps reuse the first stack entry whose live range they don't overlap, in sorted-list order, so the difference temp only takes the fallback double's slot when it is sorted before the fallback's own 64-bit temps |
| tracklin.c `initialise_track_racing_line` (0x467f90) | two 16-byte vectors in each other's slots; 30,000 compiles of orders, scopes and spellings around the best version stayed there | the scopes were wrong: a new start from 4,000 random scope assignments, scored by the number of variables in a wrong slot; then the offline slot model gave the declaration order. Final form: counters, `interpolant` and `cos_angle` at function scope, the second loop's four vectors in its own block, `do { ... } while (!finished);` |
| psdread.c `load_psd_file_from_memory` (0x41be00) | EBX/ECX tie in the pixel loop and the slot order (26 instructions) | the parameter itself is the running pointer and a local keeps the start (16 -> 4), `&data[i]` instead of `data + i`, `unsigned char pixel_data = *p++; *ptr = pixel_data;`, a counter of its own for each channel loop |
| textuser.c `install_rgb_image` | a 16-bit store reloads its value from the slot first (10,000 variants) | the value is an `unsigned short` local, not `unsigned int` |
| textuser.c `install_one_bit_alpha_image` | jumps between "one register wrong" and "two slots swapped" | collect variants that are 0 without slots, then climb on `200 * (difference without slots) + difference` over function, branch and row scope; a dead `y = 0;` |
| 3dcamera.c (curve functions) | `fld [x]; fld y; fcompp` instead of `fcomp [y]` | Maya's `animEngine` code with `float` constants and `(float)fabs(x)` |
| d3dwrap.c `create_d3d_index_buffer` | a flag tested in a register instead of in memory (12 instructions) | the flag is `volatile` (another thread sets it) |
| cr_creat.c `update_car_network_data` | a pointer's `lea` in EDI right before its use, ours in EDX (59 instructions) | the pointer is assigned before the three calls in front of it |
| parteff.c `load_particle_effect_file` (0x469bd0) | `test edx,eax` against `test eax,edx`, and `mov eax,ecx; lea ecx,[line]; add` against `lea eax,[line]; add eax,ecx`; 45,000 variants stayed at 3 instructions | the mask written first with a local copy of the flags: `unsigned int properties = ...; if ((1 << property) & ~properties)`. The mask first *without* the local scored worse (7), so every climb left it. `buffer` at function scope gave the slots |
| 3dconstr.c `get_3d_scene_cameras_covering_point` (0x436840) | 8 instructions, slots; a model of the slot list asked for two more temps in the coverage mesh lookup; 90,000 variants | the mesh id's number read through its bit field (`((OBJECT_3D_ID_BITS *)&id)->number`, not `id >> 16`), `array[number_of_cameras] = ...` instead of `*array++`, and the id test with its operands the other way round |
| model.c `model_anti_roll_and_dive_system` (0x50f370) | frame 4 bytes too large, slots; two pointers that share slots with other values | the pointers have no names: `car_model->physics->wheels[n].wheel` is written out at each use. The second wheel's index is a local (`other_wheel`), and each loop declares its own `force`, `other_force`, `difference`, `axle` |
| wheeleff.c `get_particle_effect_light_modified_colour` (0x518450) | 13 instructions, the slots of three clamp temps | `if (flags & 4)` first instead of the `== 0` branch, `light` declared in that branch, every other local in plain r, g, b order at function scope, `x *= y` without the dead `x = x;` |
| wheeleff.c `update_car_wheel_effects` (0x517bb0) | the slots of `car_position`, `height` and `delta_time`; tens of thousands of declaration orders | scopes: `position`, `collision` and `wheel_effect_info` at function scope instead of in the wheel loop, then the declaration order |
| ui_load.c `draw_loading_screen` (0x4b74a0) | `text_x` and a clamp's inner temp in each other's slots; about 22,000 combinations | these together: the body inside `if (f()) { ... } return 1;` instead of an early return, the text's width in a local, `alpha` and `value` declared in the loop, `t /= 0.9f` for `t *= 1.1111112f` |
| ui_load.c `start_loading_screen` (0x4b7700) | 4 instructions | `volatile int loading_screen_show_text` |
| wheeleff.c `update_wheel_tyremark` (0x5180e0) | 49 instructions, slots and the scratch registers of the last pushes | `height + 0.02f` written out for each side, not `height += 0.02f`; `wheel_effect_info->status` tested instead of the equal `effect_id`; `strength = f(); strength = (float)fabs(strength);`; `colour` at function scope |
| draw3d.c `func_51bda0` (0x51bda0) | 9 instructions, slots; over 150,000 variants | the car loop inside `if (render_info->first_car)`, a plain `while (car->next)` for the last car, `scale -= 0.025f;` as its own step, `view_position` at function scope |
| ob_updt.c `update_obstacle_entity_fn` (0x4d9e80) | `track_object` in EDX, the original has EBX; 20,000 variants, `cgtrace.py --solve` "not an ordering problem" | far away from it: the tilt test as `if (a) hide = 1; else if (b) hide = 1; else if (c) hide = 1; else hide = 0;` and `hide` passed on, not the three tests joined by \|\| in the call |
| phy_coll.c `resolve_rigid_body_rigid_body_collision` (0x504aa0) | 41 instructions, six parts of two vectors in each other's slots | everything at function scope (`interpolant`, both impulse forces, magnitudes and denominators too), and each impulse limited in one statement, `m = SIGN(m) * max * (1.0f - (float)exp(-(float)fabs(m) / max));`, without locals for the sign and the limit |
| uiscript.c `read_ui_designer_script_file` (0x47db00) | first every register, later 2 stack slots; over 30,000 orders | registers: FR2's `eof` loop flag, and INHERIT as `if (prototype) ... else error`. Slots: FR2's scopes and orders in *every* case at once, `if`/`else` for `usage_flags`, then an offline search for the smallest edit of the allocator's list, which named the case (SIZE_START) and the place (between `x` and `y`). Two inner blocks (`y`, `wenum_string`) are `source uncertain` |
| ui_car.c `set_car_model_livery` (0x4abe70) | 8 instructions, registers only; 40,000 variants | a wrong prototype: `get_object_3d_scene_references_livery_id` returns `int`, our extern said `unsigned char`. Its result goes into an `unsigned char` local |
| bh_game.c `func_4eab80` (0x4eab80) | 13 instructions, slots only; over 100,000 variants | `vertex` needed exactly one more use that leaves no code: `unsigned int vertex` and `if (max_offset > limit && vertex >= 0)`, an always true test that the compiler folds only after the slots are sorted. Then the scopes and orders were solved offline with a model of both sorting passes. The dropped `if` is `source uncertain` |
| snow.c `update_snow` (0x46b4e0) | `movement.x` and `movement.y` in each other's slots, and only with a stand-in `if` and a doubled store; 12,000 declaration orders | every x/y/z/w run is one comma statement (vector macros), which ends the block at the right place without the `if`; `velocity` is a whole-vector difference, then scaled; `position` and `radius` are declared in the player loop, `angle` and `loop` at function scope. `*(int *)&y = ...` is still `source uncertain` |
| physics.c `euler_integrator` (0x4fea10) | 21 instructions, eight slots of the axes' components exchanged | the locals in logical order (three attitude pointers, `skew_angular`, `torque`, the x, y and z axis, `momentum`), the three `w = 0.0f;` together after the third axis, `momentum.w = 0.0f;` before the copy instead of clearing the target, and `&body_data->attitude[source_index]` written out in the torque call |
| model.c `model_update_force_feedback` (0x513000) | 13 of 21 variables in the wrong slot; days of declaration orders and dead statements | locals with one meaning each: `max_slip` for the loop's maximum instead of `max_speed` again, `left_surface` and `right_surface` instead of one `surface`. Also `surface_scale_bumps = MIN(right_surface->surface_scale_bumps, surface_scale_bumps);`, `value` and `car` at function scope (`car` assigned in the body), and `rl_offset` in three steps on itself (ratio, `*= 3.0f`, `CLAMP`), without a separate result |
| model.c `model_traction_system` (0x510ee0) | 19 of 33 variables in the wrong slot | FR2's steps in all six branches: `wheel_speed` is used again for the adjusted speed, `delta_rpm = MIN(rpm, delta_rpm); rpm = delta_rpm;` on two lines, `* 0.01f` written at each use without `adjusted_` locals, plain `CLAMP(speed_value, 4.0f, abs_cut_in)` without `result_` locals, nested `if`s; `ground_speed` and `wheel_speed` at function scope, `delta_rpm` in the loop. The `(unsigned char)` cast on one of the two flags is `source uncertain` |
| model.c `model_steering_input_system` (0x50f590) | 21 of 33 variables in the wrong slot, 9 bytes short behind the padding | FR2's locals, one per meaning, without the `result_` and `limited_` ones: plain `CLAMP`, `MIN` and `MAX` on the variable itself (also `*wheel_heading = CLAMP(*wheel_heading, -2.0f * steering_max, 2.0f * steering_max);`), `motion_vector`, `interpolant`, `wheel_input` and `t_value` at function scope, the others in a block of each `case`, `temp_steering` in the `slide` branch, and `else if` for the three ways of returning |
| 3dclip.c `insert_hither_vertex`, `insert_yonder_vertex` (0x449c40, 0x449f30) | 28 instructions each, the conversion of `alpha` in the wrong slot; no declaration order could give it | the deltas from the values already read (`fog_delta = fog - vertex1->fog;`), `vertex->x = vertex2->x + (float)((vertex2->x - vertex1->x) * t);` with the start value first (the same for y, u, v), `t` assigned in the body. `alpha_value` is calculated between x and y, and the last biases are added after `specular`; that order and the declaration order come from a search |
| model.c `model_input_system` (0x50d7a0) | 27 of 35 variables in the wrong slot | plain `CLAMP` and `MAX` stored straight through the pointer or member (`*gear = CLAMP(*gear, -1, ...)`, `*accelerator = MAX(...)`) without `result_` locals; the clutch test joined with `\|\|`, working branch first; `inc` and `temp` in their blocks; FR2's `signed_resolution` and `unsigned_resolution` for 127 and 255, and each position scaled in place (`accelerator_position *= unsigned_resolution;`) |

## BSS layout model (Watcom C front end)

The symbol hash, checked against 600 compiles (snd_init.c): `h = 0; for each c: h = (h<<4)+c; h = (h ^ (h>>12)) & 0xfff;`
then `h % 241`, ascending within a block.

## set_ui_object_flags_default_functions (0x4812f0, src/modules5/ui/ui_sys/ui_funcs/ui_flags.c): store scheduling

Bytes and length match; 58 relocations point at other tables because the stores come out in another order. Known: the original
stores 92 of the 96 tables (not y_graphic_offset set/get, get_animating_position_flag, set_animating_size_flag; written as
copy-paste duplicates or left out, same code), and the BSS layout is right (debug.h included after ui_object.h). The stores
form two rotated runs (first-written last in each) split by `add eax, 4`: the original splits before x_justify_offset
(74 statements first), ours after 38 statements, and the id/real-colour reload chain (EDI) goes at the end of the first run.
Our split doesn't follow the statement count (82 statements: still 38; 62: no split, `add` first). Suspects: cg
`INS_PER_BLOCK` 75 (makeblk.c `BlkTooBig`) and inssched.c `DEPS_IN_BLOCK` 20. Ruled out: every position of the id pair and the
real-colour group (7,900 variants), loop counter types.

## draw3d.c (object 530, src/unnamed/draw3d.c): 22/22, one of them uncertain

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

## restore_completed_goals (0x499ae0, src/fr3/source/unlock/reward.c): `imul` or shifts, 7 instructions

The source is right: it matches byte for byte whenever the compiler hoists the row size (20) into a temp whose address ends in 00
(CLAUDE.md, "`imul` or shifts is an accident of heap addresses"; `tools/mulwatch.py`). The original needs `imul` in add_goal_rewards and
award_goal and shifts in get_next_goal_reward and in this one. `driver.h` and `save.h` give the first three; check_all_goals after it only
fails because of the length. Ruled out: about 10,000 header sets (all single headers, pairs and up to four of the plausible ones, with and
without db_comp.h and db_track.h). Many give this function its shifts, but then not get_next_goal_reward. Spellings of
reset_completed_goals and of this function don't move its address.
Evening of Dec 27 2026: the source is probably right, only the compiler's memory addresses are off. All 22 functions match with artificial types or with `network.h` included, neither of which the file would have. Headers and unused types move the
addresses through one sum only, so more header sets don't help (95,000 compiles); named locals for call results in the *earlier* functions move them independently and leave the bytes alone. Compile whole files at the real path: batch scores are
wrong for this function. The casts are real members (`get_database_car_data(name)->car_id`, `get_database_track_data(name)->track_id`, `[0x17c / 4]` is the car's `challenge_theme_type`), not applied, because `get_next_goal_reward` would be lost.

## streak.c `draw_streaks` (0x471890): two unnamed products in each other's slots (Dec 27 2026)

**The old question (both float to int conversions in `[ebp-0x18]`) is answered:** `centre`, `stretch` and `half_width` are plain floats, nine of them, not `VECTOR`s. A `VECTOR` local whose address is never taken makes the compiler
sort its temps once more after the conversions are expanded, and their temp then gets the last slot instead of the first. With floats the line is simply `alpha = 128 - (unsigned char)(MIN(1.0f, age) * 128.0f);`.
Best version, 6 of 453 instructions (not in src/ yet): `age = particle.age * 0.6f;`, `x, y, z = position - view_position; stretch_x.. = velocity; direction.xyz = x, y, z; direction.w = position.w - view_position.w;`,
`width_x.. = side`, vertices as `x - width_x * width + stretch_x * length`.
- Left: `width_x * width` (0x78) and `stretch_y * length` (0x74) are exchanged. The slot model says the number of temps is right, and that it would be 0 if `width_x * width` ranked last among its 14 equals or the MIN's result were created four temps later.
- Ruled out, because the code changes: named corners or products, scaling in place, texture coordinates or colours in locals, another order than x, y, z.
- Still possible: a `particle` pointer for the `active` test and the two copies, as in leafdraw.c, keeps every instruction.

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

- Evening of Dec 27 2026: 5 displaced variables at best (8 in src/), over about 180 forms with the right code. By the slot model no single temp more or fewer, no other weight of one value and no move of one vector's components
  gives 0, so at least two things are off. `origin` as four floats keeps the code (see draw_streaks: `VECTOR`s whose address isn't taken); the other vectors as floats change it with the present declaration order.

## trackele.c (object 140, src/modules5/track/trackele.c): 9/11

- `get_3d_ground_elevation` (0x4676f0): 29 of 473 instructions, slots and two registers (`x_step`, `z_step` swapped). `cgtrace.py --solve` gives 0 with another order of the
  stack temps, but no single change does. The offline model (validated) finds no order of the declarations better than 6 pairs in the wrong order in a million tries, so a
  temp or a scope is missing.
- `get_3d_ground_last_elevation_vertex_colour` (0x466f60): the right instructions, slots and some registers wrong. `vertex_colour` has to come after `blue`, `green` and `red`.
- Evening of Dec 27 2026, `get_3d_ground_last_elevation_vertex_colour`: every instruction and register right, two variables in the wrong slots, with FR2's structure and one return: `if (cache->object && cache->surface) { ...;
  if (geometry->flags & GEOMETRY_HAS_COLOURS) { everything } } return vertex_colour;`. That gives `vertex_colour` one use less than `blue`, `green` and `red`, so it comes after them. The three sections are equal, each with its own
  distances, interpolant, r, g and b. Left: the order of the distances against the clamps' temps (all with equal savings). Worse in the model: section variables shared at function scope, locals inside the `if`s, early returns, other clamp forms.
- `get_3d_ground_elevation`: `colours` needs exactly one more use that leaves no code; with it all slots can be right (found only with a dead `colours = NULL;`). A second register tie remains at the end of the loop and in the
  `*height` copy behind it (9 instructions).

## model.c (object 520, \fr3\source\model\model.c, 0x50b3f0-0x51378d): 80/82 (Dec 27 2026)

The two open functions have every instruction right and only stack slots wrong (the functions behind them all start at the right address):

| Address | Function | Wrong slots |
| --- | --- | --- |
| `0x50d160` | update_super_start | 15 of 26 |
| `0x50ebb0` | model_suspension_system | 36 of 63 |

- 50d160 (super start), Dec 27 2026: read the camera data through a pointer local in both branches (`raw = camera->data;`, then the angle stored through `raw`). That removes two unnamed temps at 0x70 that the original doesn't have; then only
  slots differ and the frame is 4 bytes short (0x70, original 0x74). The missing local is the original's first slot (0x18), which no instruction uses: a float with 4 or more references, used in several blocks. Ruled out as its source: 286 forms of the
  first `if`, 72 of the two forces, about 230 of the camera angle.
- 50ebb0 (suspension), Dec 27 2026: FR2's structure without `result_`/`limited_` locals has every instruction right, and the numbers of uses fit; only the order inside groups of equal ones is wrong. The original never uses slot 0xc8, and 0xc4 is
  the graph index: so either `-dot` is a named local declared before the index, or the index is a reused variable and there is one more local that only passes through the FPU. The same slots stay wrong in every solution: `wheel_position.z`/`.y`
  (0x54, 0x58), `inner_upper_tie_position.x` (0x5c) or the outer clamp of `camber_vector.y` (0x6c).
- **model.c is edited directly since Dec 26 2026.** ref/model-search/gen.py writes an older version over it.
- 5104e0 (tyre system, solved Dec 26 2026): see "a variable used again in a later block" in CLAUDE.md for the first half. The rest: FR2's second `circ` inside the `else`, `delta_angle` written inline (its slot is
  shared with two compiler temps, so it has no name), and the limited force in a variable of its own (`drag_force`, then `force`). In the `default:` case `left_wheel` is used twice, for wheel 0 and then for wheel 2. With that shape the slot solver found the order.
- The offline solver (slotc.c) stops too early on functions with 30 locals: 6,000 steps gave 30 where 150,000 steps from temperature 2.5 to 0.4 gave 12, so good shapes were thrown away. It also has to count an array listed only by its elements
  as one slot, else it never predicts our own compile. Worth trying on the seven above.
- 50fdb0 (differential, solved): `shift = data_594b00 * sign * diff;` in the first `case 2` as in its twin (written out twice it made the frame 4 bytes too large). For the slots `cat.py` said that one variable, the second clamp's result, needs one more
  reference: two statements without effect on it after its last use (`result_21 = diff;` twice) gave that. What the original really had there is unknown. `noop.py` / `noopc.py <secs> <address>...` search for such statements.
- `ref/model-search/clm.py` climbs over declaration order, scope, split initialisers and spellings together. When every seed stops at the same score the spelling is wrong, not the
  order: `cgtrace.py --solve` then shows which variable needs more or fewer uses (50c4e0: `rpm = a; rpm *= speed; rpm *= 60.0f;`).
- 510140 (brakes, solved): two ranks were wrong. `tyre` was used in one block only (cgtemps usage flag 149, 150 = several blocks), and those sort into another group. `if (!tyre) sign = 0.0f;`, with `sign` set again before it is
  read, gives no code but makes `tyre` live across a block edge (an *empty* body doesn't). `axle_index` had too many references: a second variable `axle` holds the value for the test. Order alone, 39,000 variants, had failed.
- **The globals of the car being updated (0x8f2570-0x8f260f) are one struct**, `current_model`: their order in memory is a plain sequence that no names give by hash. As separate globals 50d160 had
  2 wrong instructions, now only slots. After the change a function tuned to the old globals needs a new climb (50fae0: back to 0 in seconds; 50e780: from 98 to slots only). 0x8f2598 and 0x8f25a8 are unknown members.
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
  `ins.py` (dead tests at every statement). `FR3SRC=<path>` makes them work on another file.
- **The frame offset was guessed until Dec 24 2026** (`cgtrace.frame`), one or two slots wrong for 50dfd0, 50e450, 50e780, 50d000 and 511fb0, so `--solve`, `ord.py` and the slot searches aimed at wrong slots there. It is now read from
  the epilogue's pops. Any function given up on because of slots alone, in any file, is worth one more run.
- 50e780 (gearbox, solved with that): `disengaged_gearbox_resistance = (float)fabs(*clutch_rpm * resistance);` in one statement gives the slots, then `many.py` (every near-perfect layout compiled) found an order that keeps the registers too.
- The slot climb is in C now (`slotc.c`, gcc, `gcc -O3 -march=native -shared -static-libgcc -o slotc.dll slotc.c`): 100,000 layouts a second, declaration order and scope annealed together. `afc.py <secs> <workers> <address>...` does spellings, layouts and
  `many.py` in one go; `NEWL=1` also gives every subexpression a local of its own. `ord.py` counts missing locals: one more in 511500 (22 -> 7 wrong places) and 513000 (13 -> 9), three or four fewer in 510ee0.
- Variables used in one block only (usage flag 149, structs too) are sorted by their *internal number*, highest first, and that number follows the declaration order; everything else by references. `fit.py` predicts most random layouts exactly since it
  does that (Dec 24 2026). `loop.py <minutes> <workers> <address>...` runs all of it unattended and keeps the best version of each function in `top_<address>.c`; those have helper locals called `part_N` and aren't merged until they reach 0.
- 511500: `offset_difference` and `value` together have one reference too many (`cat.py`: 13 -> 7 without it); some 1,000 forms of those lines don't give it. 50e450 is solved, its source uncertain (docs/uncertain-matches.md).
- 50e450, how it was solved, Dec 24 2026: `limits.py` writes each `MIN`/`MAX`/`CLAMP` through a named local in several ways (compiler temps can't be ordered, named locals can). `chain.py` runs `limits.py` (NAMES=1: any intermediate value), `dropif.py` (tests whose body is dropped) and `autotool.py` in turn on all open functions.
## New files of Dec 27 2026: what is still open (5 functions)

In all of them the code is known; what differs are stack slots, or one register tie. Numbers are differing instructions by objdis.py. Before another search read "Ten new files" in docs/matching-guide.md: the scope searches that solved load_track,
create_font and 3dobjdb.c's loader came after most of these had been given up.

### physics.c (object 515, 0x4f9e30-0x501a94): 46/48

- **`initialise_rigid_body`** 0x4fb640 (5,751 bytes): 3. One register tie: `position_cm[depth_loop].z = pos.z` in the first loop is `mov ebx,[eax+2c] ... mov [ecx+ebx+588]` in the original and goes through `lea ebx,[eax+ecx]` in ours
  (2 bytes longer, inside the padding). In the allocator's fourth pass the sum has to come before the pointer, both with savings 40. A model of all four passes says: one entry fewer among the constants and named locals, or in the point loop's blocks.
  A later model of the passes (ref/irb/sim.py) says what would fix it: 2 more entries between the copies of `.z` and `.w`, 4 between `.y` and `.z`, or 7 in the `get_3d_ground_elevation` line, so something there leaves no code. Declaration order,
  scopes and the choice of loop counters (1,800 variants) don't touch this tie.
  Also without any effect on it (Dec 27 2026, ref/irb/e1.py and e2.py): an empty `if`, a doubled statement, `0` for `0.0f`, vector macros split or joined, and swapped neighbours at every plain statement of the function (896 variants), and
  5,352 random combinations of 1 to 7 of these (without the swaps). None got below the current 3 instructions.
  Ruled out: about 13,000 variants (scopes, orders, one local per case, `?:` for the axle, struct locals, dead statements at every place, all groupings of the two switches, spellings of the copy).
  Evening of Dec 27 2026, about 30,000 more compiles without a match: block cuts at and inside every statement, loop and index forms, counter types, counters shared among the 8 loops (2,520), pointer locals (`COLLISION_POINT`, `WHEEL_DATA`,
  `VECTOR`) in the last inner loop and the point loop, each vector statement in its own form (1,800), and random combinations of the ten changes that move the ties (5,760).
  Clue (compiled): with `VECTOR_COPY` as four statements and `VECTOR_SET`/`VECTOR_ADD` as one, leaving out any one of the five zero stores in the last inner loop puts every tie right; only that store is missing then, and the original has all five.
  Lead (model only): the ties also come right with exactly 5 entries fewer among the last 79 of the allocator's first list, mostly the loops' hoisted constants. So look for loop spellings that hoist five constants fewer.
- **`calculate_friction`** 0x4ffc40 (4,032 bytes): 360, slots only. The version in src was chosen for its length, which the functions behind it need. The numbers of references agree with the original's order for every variable; what is
  left is the order inside groups of equal ones (20 to 23 displaced of 69). In the original `static_z_fmax` and `force` have the first two slots, and the unused temp of `-side` the one behind.
  A model of the slot sort (ref/climb2, checked against 40 compiles without an error) says: with FR2's scopes the instructions come out right and every variable's number of references fits, but no declaration order does (21 or more
  displaced variables). Two separate things are wrong. (1) `force` and `static_z_fmax` get the first two slots only if they are created 10 to 30 temps earlier; a block opened before the relaxation length's `if` does it, but FR2 has
  three sibling blocks there and no such one. (2) With all named locals free, 6 to 12 of the 31 unnamed temps still stay out of place, with or without that block. Slot sharing doesn't explain either: these locals have no block recorded, so
  they always get a slot of their own (OW `temps.c`, `AllocNewLocal`). The slot at -0x120 is used by no instruction and must belong to a dropped temp.
  Ruled out: `x_fmax = MIN(x_fmax, max_lat_force)` and `z_fmax = MIN(z_fmax, max_long_force)` with the limits taken from them (FR2's registers say so, and the instructions stay right; 24 combinations), zeroes for the `dynamic_` values at the
  top (FR2's line numbers have gaps there), one temp more or less anywhere (with and without savings), locals moved between function and `else` scope, macro forms and casts, and the splits of the forces, limits and products into several statements.
  Evening of Dec 27 2026: 19 displaced variables at best (offline), with FR2's scopes. 900 single changes to the allocator's list, 2,699 single source changes (each judged by 250 natural declaration orders) and some 350 natural shapes gave no signal.
  Probable order of the declarations: FR2's, with the `static_` locals in the order of the `dynamic_` ones (slip_angle, slip_ratio, raw_slip_ratio, raw_slip_angle, combined_slip_ratio, combined_slip_angle), as in the zero initialisations.

### 3dclip.c and 3deffect.c (object 127, two files, the border is at 0x44ad50): 8/10 and 28/29

- **`insert_hither_specular_vertex`** 0x44a220, **`insert_yonder_specular_vertex`** 0x44a710 (twins): 94 each. Four or five displaced. The original has two 8-byte slots for the `+= bias` temps (green alone, the others together), ours one. No neutral
  rewriting, alone or in pairs, gives two.
- **`draw_heat_haze`** 0x44b1d0: 189. Eleven displaced (eight at best). In the original `u2` is in the group of the last slots (0x100), `time` and the temp of the first clamp are further in front; in ours it's the reverse. Neutral shapes that were no
  better: `u2` in the loop or inline, separate variables for the clamped values, a vertex pointer, `while` for `for`.

### Names and types still to settle

Found while writing these files, not applied yet:

- `car_states` is FR2's `physics_input_data`; with that name the globals of physics.c should fall into order without the two early externs in physics.h. model.c's `CAR_STATE` is the same struct as physics.h's `PHYSICS_DATA` (+0x228 is the interpolant).
- phy_coll.h and physics.h each have their own version of the rigid body structs, with the same offsets. They belong into one header.
- `SURFACE_STRUCT.drag` (+0x10) is used as the surface's friction, `surface_ai_grip_modifier` (+0x20) as TIR's `surface_sink_factor`.
- `TYRE_SOUND_INFO.volume` (car_parts.h) is a frequency. `CAR_ENTITY.data_dc` is the flywheel's rpm, `data_d8` the car's maximum speed.
- `func_4244c0` (textscrn.c) returns its parameter (`SCREEN *f(SCREEN *screen)`), `func_418b40` (screens.c) is the y twin of `scale_x_to_screen`, `data_58c968` (d3d.c) looks like FR2's `global_draw_text_flag`.
- draw3d.c's `draw_application_3d_fog_effect` draws the bloom.

## Leads of Dec 27 2026 (afternoon)

