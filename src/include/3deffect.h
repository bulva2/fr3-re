/* \modules5\3d\pc\3deffect.c: the effects drawn over a finished 3d scene. Header name is ours. */
#ifndef _3DEFFECT_H
#define _3DEFFECT_H

#include <rgb.h>

/* bits */
typedef enum
{
	EFFECT_3D_HEAT_HAZE = 1,
	EFFECT_3D_DEPTH_OF_FIELD = 2
} EFFECTS_3D;

typedef struct
{
	int x1;
	int y1;
	int x2;
	int y2;
} SCREEN_RECTANGLE;

extern void initialise_3d_special_effects_system(void);
extern void deinitialise_3d_special_effects_system(void);
extern void draw_3d_special_effects(float delta_time);
extern void set_3d_effects_active(int effects);
extern void set_3d_effects_inactive(int effects);
extern void disable_3d_effects(int effects);
extern void set_heat_haze_strength(float strength);
extern void set_heat_haze_depth(float depth);
extern void set_depth_of_field_strength(float strength);
extern void set_depth_of_field_depth(float depth);
extern void draw_screen_copy(SCREEN_RECTANGLE *source, SCREEN_RECTANGLE *offset, SCREEN_RECTANGLE *destination, RGB_COLOUR colour);
extern void clear_screen_copy(RGB_COLOUR colour);
extern void enable_bloom(void);
extern void disable_bloom(void);
extern void draw_bloom(RGB_COLOUR bloom_colour);

#endif
