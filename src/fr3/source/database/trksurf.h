/* db_track.c: the surfaces of the current track, and which surface each of its textures is. Header name is ours. */
#ifndef TRKSURF_H
#define TRKSURF_H

#include "surface.h"

typedef struct TEXTURE_SURFACE_STRUCT
{
	int id;
	int type;
} TEXTURE_SURFACE_STRUCT;

extern SURFACE_STRUCT *get_current_track_surface_info_data(void);
extern TEXTURE_SURFACE_STRUCT *get_database_track_texture_surface_data(int index);

#endif
