/* \modules5\track\trackld.c: loads a track and builds the sectors, objects, lights and effects of the track system from its 3D database.
   Header name is ours. */
#ifndef TRACKLD_H
#define TRACKLD_H

extern void load_track(char *trackname, int single_player);
extern void initialise_track_sector_textures(void);
extern void unload_current_track(void);

#endif
