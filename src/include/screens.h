/* \modules5\graphics\pc\screens.c: the pool of screens (textures, render targets and cube maps), locking them, and filling or drawing
   rectangles of the current target. Header name is ours. */
#ifndef SCREENS_H
#define SCREENS_H

#include <rgb.h>
#include <texfont.h>
#include <vector.h>

extern void initialise_screens(void);
extern SCREEN *get_free_screen(void);
extern SCREEN *create_texture_screen(int width, int height, int format_index, int levels);
extern SCREEN *create_render_target_screen(int width, int height, int format_index);
extern int destroy_screen(SCREEN *screen);
extern int get_screen_bytes_per_pixel(SCREEN *screen);
extern int lock_screen(SCREEN *screen, int level);
extern int unlock_screen(SCREEN *screen, int level);
extern int set_active_screen(SCREEN *screen);
extern int get_screen_pitch(SCREEN *screen);
extern unsigned char *get_screen_data(SCREEN *screen);
extern int get_screen_lock_level(SCREEN *screen);
extern int get_screen_locked(SCREEN *screen);
extern RGB_COLOUR get_screen_colour(SCREEN *screen);
extern void clear_render_target(RGB_COLOUR colour);
extern void clear_render_target_alpha(RGB_COLOUR colour);
extern int set_render_target(SCREEN *screen);
extern SCREEN *get_render_target(void);
extern void draw_texture_rectangle(float x1, float y1, float x2, float y2, RGB_COLOUR colour, SCREEN *texture);
extern void draw_3d_texture_rectangle(VECTOR *top_left, VECTOR *bottom_right, VECTOR *depth, RGB_COLOUR colour, SCREEN *texture);
extern void release_render_target_screens(void);
extern void restore_render_target_screens(void);
extern int get_screen_scaled(void);
extern float scale_x_to_screen(float x);
extern float scale_y_to_screen(float y);
extern int get_default_widescreen_mode(void);

#endif
