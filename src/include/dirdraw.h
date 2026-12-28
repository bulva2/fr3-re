/* \modules5\graphics\pc\dirdraw.c: starting Direct3D, setting the display resolution, showing the finished frame, and what happens when
   the device is lost. Header name is ours. */
#ifndef DIRDRAW_H
#define DIRDRAW_H

#include <d3d9.h>
#include <windows.h>

extern int initialise_dirdraw(int a);
extern void set_display_window(HWND window);
extern int lock_d3d_texture(D3D_TEXTURE *texture, int level, unsigned char **data, int *pitch);
extern int unlock_d3d_texture(D3D_TEXTURE *texture, int level);
extern int lock_d3d_surface(D3D_SURFACE *surface, unsigned char **data, int *pitch);
extern int unlock_d3d_surface(D3D_SURFACE *surface);
extern int lock_d3d_cube_texture(D3D_CUBE_TEXTURE *texture, int face, unsigned char **data, int *pitch);
extern int unlock_d3d_cube_texture(D3D_CUBE_TEXTURE *texture, int face);
extern int flip_screen(void);
extern int get_display_format(void);
extern void wait_for_d3d_device(void);
extern int set_display_resolution(int width, int height, int number_of_bits, unsigned int window_status);
extern void create_screen_target(void);
extern void release_screen_target(void);
extern int get_display_refresh_rate(void);
extern D3D_SURFACE *create_d3d_surface(int width, int height, int flag);
extern int free_d3d_surface(void *surface);
extern void add_device_functions(void (*lost_function)(void), void (*restore_function)(void));
extern void set_device_lost_function(void (*function)(void));
extern void set_device_restored_function(void (*function)(void));
extern void hide_screen_border(void);

#endif
