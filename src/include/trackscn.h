/* \modules5\track\trackscn.c: finds the sectors of the track that are in view and puts what stands in them into the 3D scene, with the
   shadows of the cars. Header name is ours. */
#ifndef TRACKSCN_H
#define TRACKSCN_H

#include <inst3d.h>
#include <trackdb.h>
#include <vector.h>

extern void set_track_number_of_shadow_textures(int number_of_shadow_textures);
extern void set_track_insert_tyremark_function(void (*function)(void *tyremarks));
extern void set_track_camera_light_flare_type(int type);
extern void insert_car_projections_into_track(OBJECT_3D_INSTANCE *instance, int shadow_index);
extern int scan_track_sectors_into_3d_scene(int player_index, int visible_scan_sector_distance, VECTOR *scan_origin,
	VISIBLE_SECTOR *visible_sectors, int maximum_number_of_visible_sectors);
extern void scan_track_objects_into_3d_scene(int player_index, VISIBLE_SECTOR *visible_sectors, int number_of_visible_sectors, int no_details);
extern float get_car_track_shadow_strength(OBJECT_3D_INSTANCE *car);
extern float get_car_track_shadow_height_strength_factor(OBJECT_3D_INSTANCE *car);
extern int get_car_track_shadow_dimensions(OBJECT_3D_INSTANCE *car, float *return_xmax, float *return_zmax, float *return_x, float *return_z);

#endif
