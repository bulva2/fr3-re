/* \fr3\source\entity\mobile\camera\ca_init.c: setting up cameras. Header name is ours. */
#ifndef CAMERA_H
#define CAMERA_H

#include <ent_data.h>
#include <entity.h>

extern void initialise_camera_entity(ENTITY *en, int sub_type);
extern void initialise_camera_shake(ENTITY *en);
extern void set_camera_coverage_start(ENTITY *en, float interpolant);
extern void set_camera_coverage_stop(ENTITY *en, float interpolant);
extern void deinitialise_camera_entity(ENTITY *en);
extern void reinitialise_camera_entity(ENTITY *en, int store_group);
extern void initialise_camera_position(ENTITY *en);
extern void initialise_camera_data(ENTITY *en);

extern int get_camera_entity_group(ENTITY *en);
extern int compare_camera_entity_name(ENTITY *camera_en, char *name);
extern void set_camera_viewport(ENTITY *camera_en, CAMERA_VIEWPORT *viewport);
extern int get_subject_body_visible_with_camera(ENTITY *camera_en, ENTITY *en);
extern int get_camera_follows_subject(ENTITY *camera_en, ENTITY *en);
extern void calculate_camera_attitude(ENTITY *camera_en, VECTOR *focus, VIEWPOINT *viewpoint);
extern VECTOR get_camera_focus_position(ENTITY *camera_en);
extern VECTOR get_camera_position_towards_next_camera(ENTITY *camera_en);
extern ENTITY *get_default_director_camera(ENTITY *camera_en);
extern VECTOR get_camera_blend_focus_position(ENTITY *camera_en);
extern void initialise_camera_blend(ENTITY *camera_en);
extern float get_camera_subjects_view_angle(ENTITY *camera_en);
extern int get_camera_covers_sub_objects(ENTITY *camera_en, struct CAMERA_DATA_STRUCT **cameras, int number_of_cameras);

#endif
