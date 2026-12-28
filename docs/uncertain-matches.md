# Matches with uncertain source

These functions compile to exactly the original's bytes, so they count as matching and the game behaves the same.
But one statement in each was found by search and may not be what Razorworks wrote. **To be verified when everything
else is done.** New cases go into the table, with a comment `source uncertain (docs/uncertain-matches.md)` in the source.

"Doubt" is our judgement of how unlikely the present spelling is to be the original's.

| Function | What is uncertain | Doubt |
|---|---|---|
| zlib trees.c `compress_block` (0x4053c0) | `if (isgraph(lc)) { }` where stock zlib has `Tracecv(isgraph(lc), ...)`. Any unused `(unsigned char)lc` there gives the same bytes | low: FR2 has extra lines at the same place, but what they said is a guess |
| 3dgeobuf.c `add_geometry_slot` (0x448cd0) | the order of the four `= 0` statements, and `&object_slots[number_of_geometry_slots - 1]` as the result | low |
| 3dshadow.c `draw_3d_shadow` (0x447d90) | the second local for the result of SetViewport | low |
| 3dobjvb.c `create_object_3d_database_buffers` (0x443560) | the includes `gameflow.h` and `camera.h`: only there to put the compiler on the right side of the `imul`/shift edge (tools/incsweep.py) | high: an engine file wouldn't include game headers |
| 3dobjvb.c `check_surface_points` (0x444380), `get_geometry_size` (0x444120) | a spelling found by search (stack slots) | low |
| car.c `sort_session_cars` (0x4dd360) | the empty `if (!session_en)` before the next car is read | medium |
| scrltext.c `draw_ui_scrolling_text` (0x4a6290) | `time_length = 0.0f` and `t = 0.0f` are never read. Other pairs of locals give the same bytes (`height`/`time_length`, `scroll`/`position`) | medium: zeros at the top are normal, which variables had them is a guess |
| mb_intrp.c `update_mobile_interpolant_and_vertex` (0x4d2810) | `next_vertex_interpolant = 0.0f` and `num_track_vertices = 0` are never read | medium, as above |
| spline.c `get_1d_float_from_catmull_rom_spline` (0x42b0a0) | `(float)((double)p2 * weights.x)` as the first product | medium |
| ui_gmopt.c `game_options_highlighted_function` (0x4b4dd0) | `if (!icon) x = 0.0f;`, dropped by the compiler. Any test with a dropped body after the menu bar's x_end call works | high for this test, but something of the kind was probably there |
| model.c `model_clutch_system` (0x50e450) | `position = limited_position;` written in both branches of a limit | medium: a macro could do this |
| model.c `model_limited_slip_differential` (0x50fdb0) | `result_21 = diff;` twice after its last use | high |
| model.c `model_brake_system` (0x510140) | `if (!tyre) sign = 0.0f;`, with `sign` set again before it is read | high |
| model.c `model_tyre_system` (0x5104e0) | `circ` also holds the front wheels' average rpm in the drive type `switch`: some second use of it in a later block is certain, this one is a guess. Three limits written out as `if`/`else` with named results, and the declaration order, come from a search | medium |
| bh_game.c `follow_car_ahead` (0x4ea5d0) | `if (max_offset > limit) limit = ...;`: the test is in the exe, what it assigned isn't | high for the assignment, none for the test |
| textscrn.c `func_424310` (0x424310) | `managed = format;`, never read. `__LINE__` shows that the original has one more line there | medium |
| d3d.c `func_4145c0` (0x4145c0) | `result = (long)data_5b36f4;`, overwritten by the next line | high |
| draw3d.c `func_51adb0` (0x51adb0) | `car = NULL; shadow_count = 0;` at the top and at the end of the player loop. The original's loop body had at least 4 more intermediate instructions that vanished later | medium |
| vector.c `get_2d_plane_plane_intersection` (0x429cc0) | `inv = 0.0f` at the top, never read | low |
| textuser.c `install_one_bit_alpha_image` | `y = 0;` early in the function, never read | low |
| ui_track.c `initialise_ui_track_select_screens` (0x4c41e0) | `if (row) { }`, no compare in the exe. `if (!column) { }` and `if (!track_icon[row][column]) { }` give the same bytes; 15 forms without an empty test failed | high for this test; an error check compiled out is likely |
| 3dsubobj.c `rotate_sub_scene_boundaries` | `cube_points[count].w = point.w;` right before `.w = 1.0f` | low: looks like a struct copied member by member |
| appnet.c `func_492020` (0x492020) | `message_data = 0;` at the end of the loop over a packet's messages is never read. Without it only three stack slots differ, and about 20,000 other shapes gave the same three | medium |
| d3dstate.c `set_d3d_alpha_fog_zbuffer` (0x415b30), `set_d3d_material` (0x415ee0), `set_d3d_emissive_material` (0x416040) | each copies a parameter into a local first (`zbuffer_value`, `diffuse_value` ...). Without the copy only registers differ | medium: the copy may have been a macro or a parameter of another type |
| trackld.c `load_track` (0x45e840) | `= 0.0f` in the declaration of `detail_objects_maximum_view_distance`, which is set to 0 again before its loop. 7,102 variants without it found no match | medium: a dead store |
| trackld.c `load_track` (0x45e840) | the include `windows.h`: only there for the `imul`/shift edge | high for the include, none for the code |
| carsound.c `update_car_sounds` (0x494910) | `double loading = engine_loading;` in the supercharger case. A NULL test of `sample` keeps the original's copy as well | medium |
| carsound.c `update_car_sounds` (0x494910) | `hz_per_rpm` reused for the slipstream factor in the wind noise case. With six other variables one stack slot stayed wrong | medium |
| physics.c `integrate_springs` (0x4ff000) | `min_extension` and `max_extension` are calculated and never used | low: FR2 has both locals |
| texfont.c `create_font` (0x41fa10) | in the branch for the space character: an empty `if (!GetCharABCWidthsA(...)) { }` and a `y_offset` that is never read. Without them 33 and 12 instructions differ | medium for the test (error checks were compiled out elsewhere), low for `y_offset`: nothing else uses the text metrics read there |
| texfont.c `load_font` (0x41e680) | `texture_width += texture_width;` next to `texture_height *= 2;` | medium: it does the same, but reads oddly |
| phy_coll.c `collision_check_vehicle_with_ground` (0x5029d0) | `= NULL` in the declaration of `tyre_data`, never read | medium: a dead store |
| phy_coll.c `collision_check_rigid_body_rigid_body` (0x503aa0) | the include `camera.h`: only there for the `imul`/shift edge (`mounting.h` and `safemem.h` work too) | high for the include, none for the code |
| 3dobjdb.c `func_438970` (0x438970) | `memory_ptr = initialise_scene_quick_sub_object_search(...)` in the first of the two search loops: nothing reads the result | low: the second loop has the same line, and there it is read |

## Checked, not uncertain

- Tests with an empty body (`if (!OBJECT_3D_ID_VALID(id)) { }`, `if (data_5b3778) { }`, netsys.c, trackutl.c, d3dwrap.c, ai_ig.c): their compares
  are in the exe. They are error checks whose message is compiled out.
- Values set twice in at46ec90.c, cdaudio.c and save.c: both stores are in the exe.
- Declaration orders found by search (replay.c, viewport.c and many more): ordinary code, although another order can give the same bytes.

## How to verify them

- Matching source from another build would settle most: a debug build, or FR2/TIR symbols for the same function (`ref/fr2`, `ref/tir`).
- A twin function with the same need: when one natural spelling solves both, it is probably right.
- `ref/workarounds/` (not in git) has the other matching versions.

## What was tried for a more natural source

- spline.c: about 1,900 spellings. A named local for `p3 * weights.y` gives the right order, but 4 bytes too much stack.
- ui_gmopt.c: about 20,000 variants (the forms of its twin in ui_disp.c, locals for y, statement counts, limits.py), none better.
- model_clutch_system: 1,900 plain forms of its limits, the best 4 instructions off.
- mb_intrp.c: `interpolant` holds the old value first and the new one later, and `delta_vertex_distance` (FR2's local) puts the divisor first. Keep both.

The notes from before they matched:

### `game_options_highlighted_function` (0x4b4dd0, ui_gmopt.c): 9 instructions, a register tie
The tail's `fn_set_ui_object_y_end[bar->type](bar, fn_get_ui_object_y_end[obj->type](obj) ...)` for the menu bar and the left
arrow: the original loads the bar pointer into EDX and dereferences it in place (`mov edx,[bar]; mov edx,[edx]`), ours goes
through EAX. Tried: tail spellings (float local, `offset +` first, `+ 0.0f`), the x/offset computations split into statements
or reordered, declaration orders and scopes (searchsrc auto, climbed twice). cgtrace.py --solve gets to 3 with a temp order
change but finds no source edit for it.

### get_1d_float_from_catmull_rom_spline (0x42b0a0, src/unnamed/spline.c): 4 instructions

The original multiplies `p2 * weights.x` before `p3 * weights.y`; ours always does the `.y` product first (the code generator
evaluates the operand at the larger offset first, as in vector_xyz_dot_product_function). Everything else is identical.
Ruled out (searchsrc.py, about 6,000 variants): every order of the four terms with both operand orders, all five bracketings,
a `result` local (FR2 has one) set in one expression or accumulated, two-step tangents (`t1 = p3 - p1; t1 *= 0.5f;`, which
fixed the 3-D twin), t1/t2 declaration order, `float weights[4]`, `((float *)&weights)[n]`, casts to float or double, `/ 2.0f`.
`cgtrace.py --solve` finds no register order that helps: it is the expression tree, not allocation.

### update_mobile_interpolant_and_vertex (0x4d2810, src/unnamed/mb_intrp.c): 37 instructions, a lead to 2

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
| partemit.c `update_particles` (0x46e020) | four of the eight MIN/MAX limits go through named locals and `clamped` also keeps the last size; both only move stack slots | medium |
| car.c `animate_car_object` (0x4dc280) | `if (axel_loop)` in the second loop is always true and leaves no code, only the stack slots need it | medium |
| bh_prcv.c `get_obstacle_and_best_gap_ahead` (0x4e9a80) | `gap_available = 0` written twice, equal branches for `gap_index == car_current_gap`, `data_38 = -1` | medium |
| effwrap.c `build_fullscreen_effect_buffers` (0x44e790) | `pixel_width = -1.0f; pixel_width /= width;` in two statements and three locals at function scope, only for the stack slots | low |
| leafdraw.c `func_471010` (0x471010) | only the order: `w` is the first component of each corner, and `position.x = position.x - ..` next to `position.y -= ..`; both only for the stack slots | low |
| 3dshadow.c `draw_shadow_geometry` (0x448420) | `light_direction = &light;` (the parameter reused for the transformed direction): one address-of without a new variable is certain, but `vp = &view;` or `vp = &matrix;` give the same bytes | medium |
| bh_prcv.c 0x4e9180 | `int number_of_cars = 0;` is overwritten by 6 later; without it 4 instructions differ | medium |
| bh_highl.c `behave_turn_around` (0x4e80b0) | an unreachable `switch` on the drive type after `if (!return_value)`: the string "Illegal Drive Type: %d" is in the exe without any code using it, and FR2 has the locals `gearbox_data` and `drive_type`; what the cases do is a guess | low (the string itself is certain) |
| 3dr_ffp1.c 0x4527f0, 3dr_ffp2.c 0x455fd0 | the parameter `matrix` is used again as a pointer to `view` and `world` | medium |
| 3dr_ffp1.c 0x452c60, 3dr_ffp2.c 0x456440 | the surface loop as `if` and `do`, where the other functions have a `for` | medium |
| 3dr_vps1.c 0x458400 | a render state value goes through a local | medium |
| phy_dbg.c 0x508e50, 0x50ad80 | which loops share a counter or a pointer pair comes from a search | medium |
| db_body.c `get_closest_database_body` (0x51eb20) | `best_ratio` and its test after the loop (`if (best_ratio < 0.5f) unused = 0.0f;`) leave no code. Some later use of the ratio must exist: without one it stays in an FPU register. The original's body may have been an error check | medium |
| db_body.c `initialise_body_database` (0x51df00), `calculate_body_dimensions_from_collision_spheres` (0x51ed20) | the local `first_mass`, and the order of the dimension function's declarations, come from a search | low |
| netsys.c `func_433980` (0x433980) | the empty `if (packet.times_sent) { }`: some unused read of a 4-byte member of `packet` must be there for the stack slots, but which one is unknown (`time`, `machine_node.next`, `header.id` and the first int of `data` give the same bytes) | medium |
| d3dvert.c `func_416bb0` (0x416bb0), `func_416d60` (0x416d60) | three NULL tests of the slot (`if (data_5b6660)`) that the compiler drops. Which statements they surround is a guess: 17 groupings of guards give the same bytes, and so does `if (!slot)` with a dead assignment after the counts and the key | high for the placement, low for the tests: without them the slot pointer never gets the original's registers |
| streak.c `draw_streaks` (0x471890) | which scope each local is declared in, the nested block that holds only `side`, and the `particle` pointer used for one read. That centre, stretch and side are plain floats and that `direction.w` is set last is much better supported | high for the scopes and the block, low for the rest |
- `src/unnamed/boosteff.c` 0x45d590 draw_boost_effect: only the height has a local of its own. 0x45d150 initialise_boost_ray: the declaration order comes from a search, and which of the vector's steps have a local (`sum`, `length`, `half_width`) is the simplest form that matched.
- `src/unnamed/d3dcaps.c` 0x413ef0 read_d3d_capabilities: the two alpha flags are cleared by copying `alpha_flip` (0 there). 0x414190 check_d3d_formats: the cast to `unsigned char`, `back_buffer_format` and `result` for CreateQuery came from a search.
- `src/modules5/graphics/pc/playmov.c` func_426d10, create_movie_screens, draw_movie_rectangle, func_427570: the order of the local declarations came from a search. The names of its uninitialised globals were chosen so that their hashes ascend.
- `src/unnamed/cr_ai.c`: declaration orders come from searches. 0x4e0d70: `performance_value` also holds the last call's result, and `GAMEPLAY_TYPE_7 == gameplay_type` is written the other way round from the test next to it. 0x4e1180: the exact steps of the four interpolations; an inner `control_type` hides the function's. 0x4e15a0: `acceleration` first holds the front force minimum and `rear_weight` the front brake grip, a cleaner version may exist. 0x4e1890: the front and rear halves are spelled differently, only for the stack slots.
- `src/modules5/graphics/pc/vshader.c` 0x427c00: `UsageIndex` is written through `elements[number - 1]` after `number++`; written before it, the registers differ. A macro or a pointer in the original is possible.
- `src/modules5/3d/pc/3dflares.c`: 0x445770 create_3d_flare_buffers sets `count` to the vertices of a flare buffer right before the loop that clears it (without it, 4 instructions differ; other places and constants give the same bytes). 0x447150 render_3d_flare_lens_reflection: an empty test of `index` ends a block, the original statement is unknown; `v1` and the place of `y1` came from a search. 0x445ee0, 0x446d30 and 0x447620: which corner values and sizes have a local of their own.
- `src/modules5/graphics/pc/dirdraw.c`: 0x4128b0, 0x413230 and 0x413830: the order of the declarations came from a search. 0x413230 set_display_resolution also sets `adapter_format` between the pointers it clears.
- `src/fr3/source/overlay/hud.c`: 0x52cb70, 0x52d580, 0x52e510, 0x52e740: the order of the declarations came from a search. 0x52e8c0: the last clamp of `width` is never used, only its compares are in the exe. 0x52ebd0: three clamps written out with a local each. Most names of its uninitialised globals are ours, chosen so that their hashes ascend, and one include and the place of 16 prototypes were found by search.
- `src/unnamed/trackmap.c`: 0x52f5b0 initialise_track_map and 0x52f8c0 get_track_map_extents read the vertex through pointers to locals, only for the original's stack slots (FR2 has two address-taken floats, `ox` and `oy`, there).
- `src/fr3/source/overlay/huditems.c` 0x52ff80 hud_draw_lap_times: the text row is read through an integer-cast address (`LAP_TIME_TEXT_Y`); the plain array form leaves two registers swapped.
- `src/modules5/graphics/pc/texgraph.c` 0x420c20 and 0x421c10: the order of the declarations came from a search.
- `src/unnamed/ss_creat.c` 0x4eb430 create_session_entity_fn: `if (en) en->type = type;` inside a block that tested `en` already (without the test two registers are swapped).
- `src/fr3/source/entity/mobile/soundeff/soundeff.c` 0x4dae10 get_sound_effect_listener_active: `if (director) active = 0;` after `director` was used, and every `case` sets `active` again (without it 7 instructions differ).
- `src/modules5/tool/tool.c` 0x48fce0 tool_game_window_procedure: `(unsigned char)(msg == ...)` in three of the four button tests, not in the fourth (`right` of button up). Without the casts, or with four, registers differ.
- `src/modules5/ui/ui_sys/uiscript.c` 0x47db00 read_ui_designer_script_file: `y` (SIZE_START) and `wenum_string` (TEXT) each stand in an inner block that only moves stack slots. FR2 has `wenum_string` inside the `if`.
- `src/fr3/source/entity/people/driver/ai/behave/bh_game.c` 0x4eab80 func_4eab80: `if (max_offset > limit && vertex >= 0) limit = max_offset;`: the first test is in the exe, the second (always true) and the assignment aren't.
- `src/unnamed/snow.c` 0x46b4e0 update_snow: `*(int *)&y = *(int *)&particle->position.y;`. The integer load and store are in the exe, but the source may have had a plain copy and a second use of `y` that keeps it in memory.
- `src/fr3/source/model/model.c` 0x510ee0 model_traction_system: `(unsigned char)(... != 0)` for the anti-lock flag but not for the traction control flag. The exe converts the two in different ways (74 instructions differ without the cast, 80 with both).
- `src/modules5/track/trackele.c` 0x466f60 get_3d_ground_last_elevation_vertex_colour: which scope each local is in (the three equal sections split theirs differently between function, block and `if`). The statements and the single return are FR2's.
- `src/modules5/3d/pc/3dclip.c` 0x44a220 insert_hither_specular_vertex and 0x44a710 insert_yonder_specular_vertex: the order of the `+= FLOAT_TO_INT_BIAS` lines, `fog_value` calculated without the cast of its nine siblings, and the `product` local. Each only moves stack slots; the regular order, the cast and the direct form don't match.
- `src/modules5/track/trackele.c` 0x4676f0 get_3d_ground_elevation: `colours = NULL;` right before `colours = quadtree->surfaces[surface].colours;`. It leaves no code but adds one use of `colours`; without it 17 instructions differ. Something else in that block probably used `colours` once more.
- `src/fr3/source/physics/physics.c` 0x4fb640 initialise_rigid_body: in the sphere case, commas instead of semicolons between the eight `SET_POINT_MEMBERS` calls, and that macro beside `SET_POINT_POSITION`, which create_rigid_body needs as one expression. A single comma after point 3 in a list of 32 plain statements matches as well (a typo?); without any comma it doesn't.
- `src/fr3/source/unlock/reward.c` (0x499940, 0x499ae0 and the functions before them): which headers are included and which call results have a local of their own. Hundreds of combinations give the original's shifts and `imul`s; the one taken uses each spelling for all of its kind. Nothing in the file needs `save.h` and `safemem.h`. Not tried on Windows, where the compiler's heap can have a second layout.
- `src/fr3/source/model/model.c` 0x50d160 update_super_start: `camera_fov` declared in a block of its own in both branches. One pointer for the whole camera part, or no pointer, doesn't match.
- `src/modules5/3d/pc/3deffect.c` 0x44b1d0 draw_heat_haze: `number_x = RANDOM_NUMBER();` before `next_x`, while `next_y` has the macro in its expression. Without the local, or with one in both, it doesn't match.
- `src/fr3/source/model/model.c` 0x50ebb0 model_suspension_system: `inner_upper_tie_position.y += ...` between the `x` and `y` lines of inner_lower's copy, outer_upper's `y` after outer_lower's copy, and five SIGN/CLAMP results set by `if`/`else` into named locals. FR2 has no such locals; probably another plain form gives the same list. With the macros or the regular order 60 to 80% of the bytes differ.
- `src/fr3/source/physics/physics.c` 0x4ffc40 calculate_friction: the results of all limits and signs down to `min_long_force` are named locals set by `if`/`else`, those after it are plain CLAMP and SIGN. FR2 has no such locals. The form says nothing about how the source was written: with so many named results the slot search has enough freedom to reach made-up targets nearly as well as the original's (control of Dec 28 2026). A block that opens there, with plain macros, doesn't fit, and `static`/`__inline` helpers aren't expanded by our compiler. Best lead for a plainer form, not compiled: `min_long_force` with a plain MIN and the last block opening at `slow_applied_value`. In model_suspension_system the same control gives the five named results some support, but none to the exact order of the statements. model_input_system matches with plain macros in FR2's exact declaration order, so model.c most likely used plain macros throughout.
