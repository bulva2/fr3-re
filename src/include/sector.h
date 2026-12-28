/* sector.c: the ten sectors a track is divided into, and which obstacles stand in each. Header name is ours. */
#ifndef SECTOR_H
#define SECTOR_H

#include <entity.h>

extern void create_sector_entities(void);
extern void destroy_sector_entities(void);
extern ENTITY *get_sector_from_interpolant(float interpolant, int offset);
extern ENTITY *get_first_sector(void);
extern ENTITY *get_next_sector(ENTITY *sector);
extern void balance_obstacles_between_sectors(void);

#endif
