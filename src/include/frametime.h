/* frametime.c: the time functions. Header name is ours. */
#ifndef FRAMETIME_H
#define FRAMETIME_H

extern float frame_time;

extern void initialise_timer(void);
extern void update_frame_time(void);
extern unsigned long get_time_in_milliseconds(void);

#endif
