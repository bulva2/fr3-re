/* \modules5\3d\pc\3dflares.c: draws the light flares, the reflections they make in the camera's lens and on a wet track, the sun's
   reflection and the lights along the track. Header name is ours. */
#ifndef _3DFLARES_H
#define _3DFLARES_H

#include <obj3d.h>
#include <rgb.h>
#include <vector.h>

extern void initialise_3d_flare_system(int count);
extern void deinitialise_3d_flare_system(void);
extern void reset_3d_flare_textures(void);
extern void set_3d_flare_textures(int flare_type, TEXTURE *texture, TEXTURE *reflected_texture);
extern void set_3d_flare_lens_texture(int lens_type, TEXTURE *texture);
extern void reset_3d_flare_list_system(void);
extern void render_3d_light_flares(void);
extern void render_3d_track_specular(TEXTURE *texture, VECTOR *light_position, RGB_COLOUR *light_colour, float scale);
extern void set_lens_reflections_enabled(int enabled);
extern void begin_3d_track_lights(TEXTURE *texture);
extern void render_3d_track_lights(int number_of_lights, VECTOR *lights);
extern void end_3d_track_lights(void);

#endif
