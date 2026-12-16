/* \fr3\source\game\ga_cheat.c: the cheat codes. Names from FR2. */
#ifndef GA_CHEAT_H
#define GA_CHEAT_H

#include <control.h>

extern void initialise_cheat_system(EVENT *ev);
extern void deinitialise_cheat_system(EVENT *ev);
extern int get_cheat_system_active(void);

#endif
