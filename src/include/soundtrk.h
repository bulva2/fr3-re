/* The music of the menus and the races (src/unnamed/soundtrk.c). Header name is ours; function names are from FR2 where it
   has them. */
#ifndef SOUNDTRK_H
#define SOUNDTRK_H

extern void initialise_soundtrack_system(void);
extern void deinitialise_soundtrack_system(void);
extern void load_ingame_soundtrack(void);
extern void load_frontend_soundtrack(void);
extern void start_frontend_music(void);
extern void start_ingame_music(void);
extern int stop_music(void);

#endif
