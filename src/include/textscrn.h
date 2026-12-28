/* \modules5\graphics\pc\textscrn.c: textures that can be rendered to (screens), with their own depth buffers. Header name is ours. */
#ifndef TEXTSCRN_H
#define TEXTSCRN_H

#include <texfont.h>

extern void restore_texture_screen(SCREEN *screen);
extern void initialise_texture_screen(SCREEN *screen, int width, int height, int format_index, int levels, int render_target);
extern void initialise_cube_map_texture_screen(SCREEN *screen, int size, int format_index, int levels, int render_target);
extern SCREEN *textscrn_stub_4244c0(SCREEN *screen);

#endif
