/* The mountings of cameras. Header name is ours; the function names follow FR2's pattern. */
#ifndef MOUNTING_H
#define MOUNTING_H

#include <ent_data.h>
#include <file_tag.h>

/* mo_creat.c */
extern ENTITY *create_mounting_entity(ENTITY *camera, int sub_type);
extern CAMERA_SHAKE *create_mounting_shake(ENTITY *en);

/* mounting.c */
extern VECTOR get_mounting_offset(ENTITY *mounting_en);
extern VECTOR get_mounting_locked_position(ENTITY *mounting_en);
extern VECTOR scale_artist_car_centric_mounting_animation(ENTITY *mounting_en, ENTITY *car_en, VECTOR position);
extern VECTOR get_mounting_bound_position(ENTITY *mounting_en);
extern VECTOR get_mounting_follow_position(ENTITY *mounting_en);
extern VECTOR get_mounting_swing_position(ENTITY *mounting_en);
extern VECTOR get_mounting_transition_position(ENTITY *mounting_en);
extern VECTOR get_mounting_track_position(ENTITY *mounting_en);
extern VECTOR get_mounting_previous_camera_position(ENTITY *mounting_en);
extern VECTOR get_mounting_side_position(ENTITY *mounting_en);
extern void keep_mounting_above_ground(ENTITY *mounting_en);
extern float get_mounting_subject_scale(ENTITY *mounting_en, ENTITY *subject_en);
extern void set_mounting_shake_speed(ENTITY *mounting_en, float time);

/* mo_load.c */
extern ENTITY *load_mounting(ENTITY *camera, TAG_MEMORY_FILE *file_ptr);

#endif
