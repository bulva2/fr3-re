/* Entity system, track.c (our name, after FR2's file layout). Names from FR2's pattern;
   FR2 names the create/destroy functions plain create_entity_fn/destroy_entity_fn (static); ours carry the type so match.py can tell them apart. */

#include <stddef.h>
#include <entity.h>

ENTITY *track_entity;
void set_track_entity(ENTITY *en);
extern void create_sector_entities(void);
extern void destroy_sector_entities(void);

// FUNCTION: 0x4eef90
ENTITY *create_track_entity(void)
{
	ENTITY *en = create_entity(ENTITY_TYPE_TRACK, 2);

	set_track_entity(en);
	create_sector_entities();
	return en;
}

// FUNCTION: 0x4eefb0
void destroy_track_entity(void)
{
	fn_destroy_entity_family[track_entity->type](track_entity);
	destroy_sector_entities();
	set_track_entity(NULL);
}

// FUNCTION: 0x4eefd0
void set_track_entity(ENTITY *en)
{
	track_entity = en;
}

// FUNCTION: 0x4eefe0
ENTITY *get_track_entity(void)
{
	return track_entity;
}
