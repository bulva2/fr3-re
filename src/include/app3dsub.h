/* \fr3\source\app3d\app3d.c: the parts of the 3D side that other files start. Header name is ours. */
#ifndef APP3DSUB_H
#define APP3DSUB_H

extern void build_application_dynamic_object_lists(void);
extern void deinitialise_application_misc_objects(void);
extern void update_application_effects(float delta_time);
extern void draw_application_2d_scene(void);
extern void initialise_application_tyremarks(void);

#endif
