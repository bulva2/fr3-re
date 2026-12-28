/* \modules5\3d\3dsubobj.c: preparing a scene for finding its sub objects quickly. Header name is ours. */
#ifndef SCENEOBJ_H
#define SCENEOBJ_H

#include <obj3d.h>

extern char *initialise_scene_quick_sub_object_search(object_3d_id_number scene_id, char *memory_ptr, int *unique_indices_mem, int *total_indices_mem);
extern void initialise_scene_visible_sub_objects(object_3d_id_number scene_id);

#endif
