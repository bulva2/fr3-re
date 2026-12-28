/* \modules5\track\trackqd.c: building a sector's quadtree and finding the triangle under a position. The types are in trackqd.h. Header
   name is ours. */
#ifndef TRKQUAD_H
#define TRKQUAD_H

#include <trackdb.h>
#include <vector.h>

extern void build_track_sector_quadtree(TRACK_SECTOR *sector);
extern void destroy_track_sector_quadtree(TRACK_SECTOR *sector);
extern int get_track_sector_quadtree_triangle(TRACK_SECTOR *sector, VECTOR position, int *surface, unsigned short **indices, int *index);

#endif
