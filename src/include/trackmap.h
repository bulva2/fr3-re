/* The map of the track that is drawn over the race. Header name is ours. */
#ifndef TRACKMAP_H
#define TRACKMAP_H

#include <entity.h>
#include <obj3d.h>

extern void initialise_track_map(float x, float y);
extern void set_track_map_position(float x, float y);
extern void deinitialise_track_map(void);
extern void set_track_map_track_texture(TEXTURE *texture);
extern void set_track_map_object_texture(TEXTURE *texture);
extern void draw_track_map_overlay(ENTITY *car_en);

#endif
