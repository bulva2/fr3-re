# Differences between the Czech and the international version

The international exe (EN/FR/DE/IT/ES release and Steam) was built on Oct 6 2004, the Czech one on Dec 20 2004. The Czech version is therefore the
**newer** one: most differences are fixes made in those two and a half months, not things made for the Czech market. Both exes are the same size.

The list is complete for the code, since both exes are rebuilt byte for byte from this source. What the effects are in the game was read from the code,
not tried out. The code of the international version is in [`src/int/`](../src/int).

## What a player can notice

| | International (Oct 6 2004) | Czech (Dec 20 2004) | Source |
| --- | --- | --- | --- |
| **Language** | the one the installer wrote to the registry (`HKLM\Software\Empire Interactive\Ford Racing 3`, `Language`): English, French, German, Italian or Spanish; English if there is none | always Czech | `language.c` |
| **Language table** | 7 languages | 9: Czech and Russian added (their speech files are the English ones) | `translat.c`, `as_spch.c` |
| **Font** | *Legal Issues*, from `FONTS\` | *MS UI Gothic*, from `FONTS\CZECH\` (the title font is *Trebuchet MS Bold* in both) | `appfonts.c` |
| **B key** | shows and hides a border around the picture, in races and in menus: a testing leftover | removed; the border is switched off when the game starts | `controls.c`, `gamesys.c` |
| **Collision option** when creating a network game | hidden, the options below it move up | shown | `ui_ntcre.c` |
| **Connection to a network game lost** | you're back in the menu without a word | a message tells you | `appnet.c`, `gf_funcs.c`, `ui_gamef.c`, `ui_ntmen.c` |
| **Network button** without a working network | can be chosen | hidden and disabled | `ui_multi.c`, `netsys.c` |
| **Position in a network race** | counts only the players still connected | also counts players who left, and adds the ones who already finished to your position | `netrac.c` |

## Fixes in the Czech version

**Network races** (`netrac.c`, `netsys.c`, `gd_funcs.c`)
- When the time runs out while you're in the pause menu, the menu is closed and the race continues before it's ended. The international version ends the race with the menu open.
- Cars that retired or finished are counted (two new functions).
- A finishing time of 0 is sent as the negative position, so players without a time keep their order.
- A negative latency is sent as 0.
- The network only starts if a usable network adapter was found.
- Opponents with negative ranking points no longer count when online race points are given.

**Graphics after the display was lost** (switching to another window and back)
- `effwrap.c`: the buffers of the fullscreen effects are filled again when they are created again. For that, one long function was split in two. Textures, surfaces and buffers are released through functions of the engine and their pointers cleared.
- `boosteff.c`: the boost effect gets its surface and texture again. The international version keeps the old pointers.
- `uigraphc.c`: menu graphics are only destroyed if they were loaded.

**Replays** (`model.c`, `relay.c`)
- The controller type is looked up by the car's physics id instead of the player's number.
- In a relay race it is carried over to the next car at the handover.

**Other**
- `gameloop.c`, `timeaccl.c`: the frame rate index is checked before it's used as an array index.
- `soundsys.c`: a new sound instance starts with the frequency of its sample. The international version doesn't set it.
- `ui_rcres.c`: the text buffer of the race results has 64 characters instead of 32.

## Differences without an effect

- `winmain.c`: the build date in crash logs, `Oct 06 2004 17:35:42` and `Dec 20 2004 15:50:31`.
- `backrend.c`, `joystick.c`, and lines in many of the files above: other line numbers in error messages, because lines were added or removed.
- `language.c`: `get_default_language` returns 2 instead of 4. Nothing calls it.
- `3dobjtex.c`, `en_list.c`, `hud.c`, `physics.c`, `ui_car.c`, `ui_chall.c`, `ui_drrat.c`, `ui_init.c`, `ui_rewrd.c`: the same code. Only the order of some variables in memory differs,
  and in `3dobjtex.c` how one multiplication is compiled. (`physics.c` has another line number too.) That `hud.c` calls six variables by other names is our guesswork, not the original's.

## Functions only one version has

| Version | Functions |
| --- | --- |
| Czech (10) | `build_fullscreen_effect_buffers`, `release_boost_surfaces`, `restore_boost_surfaces`, `get_gameflow_disconnected_message_required`, `set_gameflow_disconnected_message_required`, `gamef_message_function`, `net_menu_message_function`, `count_network_race_cars`, `get_network_race_machine_finished`, `get_number_of_fixed_frame_rates` |
| International (1) | `toggle_debug_border_event` |

That gives 6,792 game functions in the Czech exe and 6,783 in the international one.

## Game files

Compared: an installed Czech version and the Steam version. Of about 2,000 files these differ:

| | International (Steam) | Czech |
| --- | --- | --- |
| **Fonts** | `FONTS\` | `FONTS\CZECH\`, `FONTS\RUSSIA\`, `FONTS\STANDARD\` |
| **Intro videos** | `ANIMS\intro_pc.wmv` | `ANIMS\US\`: `empire30`, `gstar30`, `intro30`, `razor30` |
| **Texts** | all 12 `LANGUAGE\TLATE_*.DAT` have other contents | |
| **Setup program** | `CONFIG\syscfg.exe`, `cfg_logo.dll` and all 9 `str_*.dll` have other contents; also has `eucfgdmo.exe` | |
| **Boot graphics** | `GRAPHICS\BOOT\graphics.pcg` has other contents | |
| **Extras** | `README\` in five languages, `REDIST\wmfdist.exe` | `CtiMne.txt` |

All cars, tracks, sounds, shaders and other graphics are identical. Because of the fonts, an exe only works with the files of its own version.
