/* \fr3\source\database\db_track.c: the databases of tracks and of their surfaces. The types are in db_track.h. Header name is ours. */
#ifndef TRKBASE_H
#define TRKBASE_H

#include <linklist.h>

extern void initialise_track_database(void);
extern void deinitialise_track_database(void);
extern void initialise_track_surface_database(void);
extern void initialise_track_surface_types(void);
extern void deinitialise_track_surface_database(void);
extern LINKED_LIST *get_track_database(void);
extern int get_number_of_track_surfaces(void);
extern int get_number_of_items_in_track_database(void);
extern float get_surface_type_wetness(int index);
extern int get_current_track_surface_type(void);

#endif
