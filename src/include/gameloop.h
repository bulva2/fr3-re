/* \fr3\source\game\gameloop.c: the loop the game runs in, and one step of it. Header name is ours. */
#ifndef GAMELOOP_H
#define GAMELOOP_H

#include <control.h>

extern void start_gameloop(void);
extern void exit_gameloop(EVENT *ev);
extern void reset_gameloop(void);
extern float get_game_loop_time(void);
extern void set_gameloop_iteration_scale(int x);

#endif
