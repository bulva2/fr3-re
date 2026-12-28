/* \modules5\3d\pc\3dshadow.c: draws the shadow of an object into a texture, and on newer graphics cards blurs it by drawing that texture
   into another one, shifted a little. Header name is ours. */
#ifndef _3DSHADOW_H
#define _3DSHADOW_H

#include <inst3d.h>
#include <vector.h>

extern void initialise_3d_shadows(void);
extern void deinitialise_3d_shadows(void);
extern void draw_3d_shadow(OBJECT_3D_INSTANCE *instance, int shadow_index, VECTOR *light_direction, float strength, float fade, int visible);
extern void begin_3d_shadows(VIEWPOINT *vp);
extern void end_3d_shadows(void);

#endif
