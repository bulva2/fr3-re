/* \modules5\graphics\pc\playmov.c: playing AVI and WMV movies through DirectShow into textures. Header name is ours. */
#ifndef PLAYMOV_H
#define PLAYMOV_H

#include <rgb.h>

extern void initialise_movie_system(void);
extern int open_movie(char *filename, int loop);
extern void close_movie(void);
extern void destroy_movie(void);
extern void reopen_movie(void);
extern int update_movie(void);
extern void draw_movie(float x1, float y1, float x2, float y2, RGB_COLOUR colour);
extern void draw_movie_fade_out(float time, float length);
extern void set_movie_playback_volume(float volume);

#endif
