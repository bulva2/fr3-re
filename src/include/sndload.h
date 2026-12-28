/* sndload.c: loading the sounds of the menus and of a race. Header name is ours. */
#ifndef SNDLOAD_H
#define SNDLOAD_H

extern void load_frontend_sounds(void);
extern void unload_frontend_sounds(void);
extern void load_ingame_sounds(void);
extern void unload_ingame_sounds(void);
extern int get_misc_sound_bank(void);

#endif
