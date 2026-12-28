/* \modules5\3d\3dscene.c: starting, flushing and ending the rendering of a frame. Header name is ours. */
#ifndef RENDSYS_H
#define RENDSYS_H

#include <3denvset.h>
#include <3dscene.h>

extern int begin_rendering_system(void);
extern void end_rendering_system(void);
extern void abort_rendering_system(void);
extern void flush_rendering_system(void);
extern void wait_rendering_system(void);
extern void setup_environment_lights_in_scene(ENV_3D *env);
extern SCENE_SHADOW *get_object_3d_shadow(void);

#endif
