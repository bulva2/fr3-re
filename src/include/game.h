/* The game's flow (\fr3\source\game\*, objects 249-264): attract mode, game events, the game loop. Header name is ours;
   functions not decompiled yet keep their addresses. */
#ifndef GAME_H
#define GAME_H

#include <control.h>

/* gf_atr.c */
extern void initialise_attract_mode(void);
extern void update_attract_mode(int stage);
extern void exit_attract_mode(EVENT *ev);
extern int get_attract_mode_running(void);

/* object 258 (gameevnt.c, ours) */
extern void set_game_focus_lost_function(void);
extern void activate_attract_mode_exit_event(void);
extern void initialise_session_events(void);
extern void initialise_attract_mode_events(void);

#endif
