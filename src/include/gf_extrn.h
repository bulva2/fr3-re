/* \fr3\source\game\gf_extrn.c: starting, pausing and ending a race. Header name is ours.
   end_race_intro and end_race_outro_and_events are in gameflow.h: moving them out moves snd_init.c's BSS. */
#ifndef GF_EXTRN_H
#define GF_EXTRN_H

#include <control.h>

extern void initialise_game_components(void);
extern void deinitialise_game_components(void);
extern void start_race_intro(void);
extern void exit_race_outro_callback(EVENT *ev);
extern void gameflow_pause_race_with_ev(EVENT *ev);
extern void gameflow_pause_race(int player_index);
extern void gameflow_unpause_race_for_exit(void);
extern void gameflow_unpause_race(void);
extern void gameflow_unpause_local_race(void);
extern void gameflow_restart_race(void);
extern void gameflow_end_race(void);
extern void gameflow_pause_network_race(int local);
extern void gameflow_unpause_network_race(void);
extern int get_max_ai_drivers_for_race(void);
extern void get_min_max_ai_drivers_for_race(int *minimum, int *maximum);
extern void clamp_race_options(int *ai_drivers, int *laps, int game_type);
extern void start_quick_race(char *track_name, char *car_name, int game_type);
extern void gameflow_start_network_race(void);
extern void gameflow_abort_network_race(void);

#endif
