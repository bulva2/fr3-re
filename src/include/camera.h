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

#endif
