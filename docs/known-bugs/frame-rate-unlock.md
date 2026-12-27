# Frame rate jumps from 122 to the monitor's refresh rate, and the game speeds up

| | |
| --- | --- |
| Affects | The original `fr3.exe`, and a build of this repository (same code) |
| Seen on | A 180 Hz monitor: 122 fps at first, then 180 fps after about a lap of driving |
| Where | `wait_for_fixed_frame_rate` and `game_delta_time_begin_frame` in [timeaccl.c](../../src/fr3/source/misc/timeaccl.c), `get_time_in_tenths_of_milliseconds` in [frametime.c](../../src/unnamed/frametime.c) |
| Status | Cause found in the code and reproduced in a simulation of it; not yet observed inside the running game. Not fixed |

## Symptom

The game normally runs at about 122 fps. At a random moment it jumps to the monitor's refresh rate and stays there, and
everything moves faster: about 1.5 times normal speed at 180 fps. Monitors of 120 Hz or less aren't affected noticeably.

## Cause

**The normal limit is 121.95 fps.** The game only steps at the rates in `fixed_frame_rates`; the fastest is 120 fps. Its time per
frame is cut to whole 0.1 ms units, 83 of them. Turning that back into units gives 82.9999, which is cut to 82, so the game waits
8.2 ms per frame: 10000 / 82 = 121.95.

**The limiter breaks when the clock goes backwards.** Every frame it calculates

```c
unsigned int elapsed = get_time_in_tenths_of_milliseconds() - last_high_precision_system_timer_value;
```

1. If the clock is now behind the last frame's time, the unsigned result wraps to about 4.29 billion (some 5 days).
2. That is longer than any frame time, so the game doesn't wait.
3. If it happens in the first calculation, the game picks the slowest rate, 1 fps, and moves the last frame's time a full second
   ahead. If it happens while waiting, that time moves 8.2 ms ahead, and the next frame has the same problem.
4. From then on the last frame's time is always in the future and moves further ahead every frame. The limiter stays off.

Only vsync is left (`PresentationInterval = 1` in fullscreen), which is why the frame rate becomes the refresh rate.

**The clock can go backwards** because `get_time_in_tenths_of_milliseconds` combines two Windows clocks. It uses
`QueryPerformanceCounter`, but when that differs from `timeGetTime` by more than 2 ms it returns `timeGetTime` instead. If
`timeGetTime` is behind at that moment, the time jumps back. The check depends on a variable that is never set, `check`; in the
game loop it happens to be 1 (left in EDI by `gameloop`), so it is always on there.

**The game speeds up** because it advances at least 8.3 ms per frame, the step of its fastest rate. At 180 fps that is
180 * 0.0083 = 1.49 seconds of game time per second.

**It looks random** because it needs a short delay in Windows at the wrong moment of a frame. Most likely this is background
activity, but that part isn't proven.

## Evidence

- The limiter's formulas, run on real Windows clocks, went from 122.0 to 179 fps without any help and stayed there.
- On a simulated clock, one late update of `timeGetTime` broke the limiter in this share of 100 runs:

  | Delay | Frame ready in 0.5-3 ms | Frame ready in 5 ms |
  | --- | --- | --- |
  | 4 ms | 11-19% | 0% |
  | 15 ms | 26% | 26% |

## When it goes back to normal

These follow from the code and haven't been tried in the game.

- Loading a new race, which restarts the clock (`reset_gameloop`).
- The end of a slow motion sequence (`unzero_time_acceleration`).
- By itself after about 40 minutes at 180 fps, when the last frame's time has wrapped around.
- Pausing and unpausing a race does **not** help: it doesn't restart the clock.

## Workaround

Set the monitor to 120 Hz, or limit the game to 120 fps in the graphics driver. The limiter can still break, but the speed stays
right (120 * 0.0083 = 1.0).

## Fix

Not applied: `src/` has to keep matching the original, so a fix has to live outside it. In both functions, treat a negative elapsed
time as a clock that went back, and start again from now:

```c
if ((int)elapsed < 0)
{
	last_high_precision_system_timer_value = get_time_in_tenths_of_milliseconds();
	elapsed = 0;
}
```

It is needed after each of the three places that calculate `elapsed`, including the one inside the waiting loop. With this check no
simulated delay broke the limiter.
