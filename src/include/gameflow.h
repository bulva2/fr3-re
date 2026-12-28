/* The state of the game as a whole (0x49c580-0x49ca50, not decompiled yet). Header name is ours. */
#ifndef GAMEFLOW_H
#define GAMEFLOW_H

#include <control.h>

extern int get_gameflow_gameplay_type(void);
extern int get_gameflow_gameflow_type(void);
extern int get_gameflow_race_state(void);
extern void set_gameflow_race_state(int state);
extern struct LINKED_LIST_ELEMENT_STRUCT *get_gameflow_current_track_element(void);
extern void end_race_intro(void);
extern void end_race_outro_and_events(void);
extern void initialise_game_events(void);
extern unsigned short *get_driver_profile_high_score_name(void);
extern int get_driver_profile_screen_mode(void);
extern int get_driver_profile_default_camera(int player_index);

/* the time of the last frame, and the functions that slow it down */
extern float game_delta_time;

extern void zero_time_acceleration(void *ev);
extern void unzero_time_acceleration(void);

#endif
