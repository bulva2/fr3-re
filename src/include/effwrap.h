/* \modules5\3d\pc\effwrap.c: effects that draw the whole screen through textures. Names are ours. */
#ifndef EFFWRAP_H
#define EFFWRAP_H

typedef struct
{
	unsigned int valid : 1;
	unsigned int index : 31;
} FULLSCREEN_EFFECT_HANDLE;

typedef enum
{
	EFFECT_SURFACE_NONE = 1,
	EFFECT_SURFACE_SCREEN,
	EFFECT_SURFACE_1,
	EFFECT_SURFACE_2
} EFFECT_SURFACES;

extern void initialise_fullscreen_effects(void);
extern void deinitialise_fullscreen_effects(void);
extern FULLSCREEN_EFFECT_HANDLE create_fullscreen_effect(int width, int height, int unknown_18, int blur_size, unsigned char alpha, int type);
extern void release_fullscreen_effect(FULLSCREEN_EFFECT_HANDLE handle);
extern void set_fullscreen_effect_vertex_shader(FULLSCREEN_EFFECT_HANDLE handle, int vertex_shader, int vertex_shader_data);
extern void set_fullscreen_effect_pixel_shader(FULLSCREEN_EFFECT_HANDLE handle, int pixel_shader);
extern int draw_fullscreen_effect(FULLSCREEN_EFFECT_HANDLE handle, int alpha_blend, int set_states, int restore_target, int use_pixel_shader,
	int source, int target, int pass);
extern void get_fullscreen_effect_surface(FULLSCREEN_EFFECT_HANDLE handle, int surface_type, void **surface, void **texture);

#endif
