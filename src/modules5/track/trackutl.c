/* \modules5\track\trackutl.c: the texture lists of the loaded track, its light, and small functions that look things up in it.
   Names are TIR's where it has them (it kept these functions in trackini.c), otherwise ours. Original range 0x464ab0-0x465927. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <memalloc.h>
#include <safemem.h>
#include <vector.h>
#include <rgb.h>
#include <obj3d.h>
#include <trackdb.h>
#include <3denvset.h>
#include <3dview.h>
#include <flares.h>
#include <tracklin.h>

#define NUMBER_OF_TRACK_TEXTURE_COUNTERS 8
#define OBJECT_3D_IDS_EQUAL(a, b) ((a).type == (b).type && (a).unknown_8 == (b).unknown_8 && (a).database == (b).database && \
	(a).number == (b).number)
#define OBJECT_3D_ID_NUMBER(id) ((unsigned int)(id) >> 16)

struct TEXTURE_LIST
{
	int unknown_0;
	int number_of_textures;
	int number_of_palettes;
	int maximum_number_of_textures;
	int maximum_number_of_palettes;
	TEXTURE **textures;
	void **palettes;
};

extern void reset_texture_list(TEXTURE_LIST *list);
extern void add_texture_to_texture_list(TEXTURE_LIST *list, TEXTURE *texture);
extern void merge_texture_lists(TEXTURE_LIST *destination, TEXTURE_LIST *source);
extern TRACK_OBJECT_3D_DATABASE *get_object_3d_database(object_3d_id_number id);
extern int get_object_3d_number_of_scene_links(object_3d_id_number id);
extern TRACK_OBJECT_PLACEMENT *get_object_3d_scene_links(object_3d_id_number id);
extern OBJECT_3D_ID_BITS get_object_3d_scene_link_type_id_from_name(object_3d_id_number database_id, char *name);
extern char *get_object_3d_camera_name_from_id(object_3d_id_number camera_id);
extern int get_object_3d_number_of_texture_transformations(object_3d_id_number id);
extern object_3d_id_number *get_object_3d_texture_transformation_ids(object_3d_id_number id);
extern TEXTURE **get_object_3d_opaque_texture_list(TRACK_OBJECT_INSTANCE *instance, object_3d_id_number id, int *count);
extern TEXTURE **get_object_3d_translucent_texture_list(TRACK_OBJECT_INSTANCE *instance, object_3d_id_number id, int *count);
extern void set_object_3d_track_specular_colour(RGB_COLOUR colour);
extern void get_object_3d_texture_has_small_palette(object_3d_id_number database_id, TEXTURE *texture);
extern void report_texture_list_usage(TEXTURE_LIST *list, char *name, int offset);
extern void set_vb_reflection_texture(TEXTURE *texture);
extern void set_vb_specular_texture(TEXTURE *texture);

void preload_texture_list(TEXTURE_LIST *list, char *name);
void preload_track_textures(void);

int track_texture_counter = 0;

int track_texture_counters[NUMBER_OF_TRACK_TEXTURE_COUNTERS];

// FUNCTION: 0x464ab0
void set_track_light_texture_ids(object_3d_id_number shadow, object_3d_id_number headlight)
{
	track_data.shadow_texture_id = shadow;
	track_data.headlight_texture_id = headlight;
}

// FUNCTION: 0x464ac0
void set_track_sun_flare_type(int type)
{
	track_data.sun_flare_type = type;
}

// FUNCTION: 0x464ad0
TEXTURE *get_track_3d_texture_from_name(char *texture_name)
{
	TEXTURE *texture = NULL;
	object_3d_id_number id = get_object_3d_texture_id_from_name(track_data.database_id, texture_name);

	if (OBJECT_3D_ID_VALID(id))
		texture = get_object_3d_texture_ptr_from_id(id);
	return texture;
}

// FUNCTION: 0x464b40
void name_track_texture_lists(void)
{
	report_texture_list_usage(track_data.horizon_textures, "HORIZON", 0);
	report_texture_list_usage(track_data.track_textures, "TRACK BASE", 0x400);
	report_texture_list_usage(track_data.track_objects_textures, "TRACK OBJECTS", 0x100);
	report_texture_list_usage(track_data.track_reflection_textures, "REFLECTION", 0);
	report_texture_list_usage(track_data.track_translucent_textures, "TRACK TRANSLUCENCIES", 0x8a0);
}

// FUNCTION: 0x464bb0
void track_texture_list_stub_464bb0(void *list)
{
}

// FUNCTION: 0x464bc0
void initialise_track_texture_lists(void)
{
	int z;
	int count;
	TEXTURE_LIST texture_list;
	object_3d_id_number specular_id;

	track_textures_preloaded = 0;
	track_texture_counter = 0;
	for (count = 0; count < NUMBER_OF_TRACK_TEXTURE_COUNTERS; count++)
		track_texture_counters[count] = 0;
	reset_texture_list(track_data.horizon_textures);
	reset_texture_list(track_data.track_textures);
	reset_texture_list(track_data.track_objects_textures);
	reset_texture_list(track_data.mini_horizon_textures);
	reset_texture_list(track_data.track_reflection_textures);
	reset_texture_list(track_data.track_translucent_textures);
	for (z = 0; z < track_data.sector_grid_height; z++)
	{
		int x;

		for (x = 0; x < track_data.sector_grid_width; x++)
		{
			TRACK_SECTOR *this_sector = get_track_sector_from_sector_indices(x, z);

			if (this_sector)
			{
				if (this_sector->base_object)
				{
					texture_list.textures = get_object_3d_opaque_texture_list(NULL, this_sector->base_object->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_textures, &texture_list);
					texture_list.textures = get_object_3d_translucent_texture_list(NULL, this_sector->base_object->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_translucent_textures, &texture_list);
				}
				if (this_sector->reflection_object)
				{
					texture_list.textures = get_object_3d_opaque_texture_list(NULL, this_sector->reflection_object->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_reflection_textures, &texture_list);
					texture_list.textures = get_object_3d_translucent_texture_list(NULL, this_sector->reflection_object->object, &texture_list.number_of_textures);
					if (texture_list.number_of_textures)
					{
#line 311 "\modules5\track\trackutl.c"
						set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to have translucent textures on a track sector reflection object");
					}
				}
				for (count = 0; count < this_sector->number_of_objects; count++)
				{
					texture_list.textures = get_object_3d_opaque_texture_list(NULL, this_sector->objects[count].instance->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_objects_textures, &texture_list);
					texture_list.textures = get_object_3d_translucent_texture_list(NULL, this_sector->objects[count].instance->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_translucent_textures, &texture_list);
				}
				for (count = 0; count < this_sector->number_of_shared_objects; count++)
				{
					texture_list.textures = get_object_3d_opaque_texture_list(NULL, this_sector->shared_objects[count].instance->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_objects_textures, &texture_list);
					merge_texture_lists(track_data.track_translucent_textures, &texture_list);
					texture_list.textures = get_object_3d_translucent_texture_list(NULL, this_sector->shared_objects[count].instance->object, &texture_list.number_of_textures);
					merge_texture_lists(track_data.track_translucent_textures, &texture_list);
				}
			}
		}
	}
	if (track_data.number_of_huge_objects)
	{
		int count;

		for (count = 0; count < track_data.number_of_huge_objects; count++)
		{
			texture_list.textures = get_object_3d_opaque_texture_list(NULL, track_data.huge_objects[count]->object, &texture_list.number_of_textures);
			merge_texture_lists(track_data.track_objects_textures, &texture_list);
			texture_list.textures = get_object_3d_translucent_texture_list(NULL, track_data.huge_objects[count]->object, &texture_list.number_of_textures);
			merge_texture_lists(track_data.track_translucent_textures, &texture_list);
		}
	}
	if (track_data.number_of_animating_objects)
	{
		int count;

		for (count = 0; count < track_data.number_of_animating_objects; count++)
		{
			texture_list.textures = get_object_3d_opaque_texture_list(NULL, track_data.animating_objects[count].instance->object, &texture_list.number_of_textures);
			merge_texture_lists(track_data.track_objects_textures, &texture_list);
			texture_list.textures = get_object_3d_translucent_texture_list(NULL, track_data.animating_objects[count].instance->object, &texture_list.number_of_textures);
			merge_texture_lists(track_data.track_translucent_textures, &texture_list);
		}
	}
	if (track_data.number_of_moveable_objects)
	{
		int count;

		for (count = 0; count < track_data.number_of_moveable_objects; count++)
		{
			texture_list.textures = get_object_3d_opaque_texture_list(NULL, track_data.moveable_objects[count].instance->object, &texture_list.number_of_textures);
			merge_texture_lists(track_data.track_objects_textures, &texture_list);
			texture_list.textures = get_object_3d_translucent_texture_list(NULL, track_data.moveable_objects[count].instance->object, &texture_list.number_of_textures);
			merge_texture_lists(track_data.track_translucent_textures, &texture_list);
		}
	}
	if (OBJECT_3D_ID_VALID(track_data.mini_horizon_id))
	{
		texture_list.textures = get_object_3d_opaque_texture_list(NULL, track_data.mini_horizon_id, &texture_list.number_of_textures);
		merge_texture_lists(track_data.horizon_textures, &texture_list);
		texture_list.textures = get_object_3d_translucent_texture_list(NULL, track_data.mini_horizon_id, &texture_list.number_of_textures);
		merge_texture_lists(track_data.horizon_textures, &texture_list);
	}
	if (OBJECT_3D_ID_VALID(track_data.horizon_id))
	{
		texture_list.textures = get_object_3d_opaque_texture_list(NULL, track_data.horizon_id, &texture_list.number_of_textures);
		merge_texture_lists(track_data.horizon_textures, &texture_list);
		texture_list.textures = get_object_3d_translucent_texture_list(NULL, track_data.horizon_id, &texture_list.number_of_textures);
		merge_texture_lists(track_data.horizon_textures, &texture_list);
	}
	specular_id = get_object_3d_texture_id_from_name(track_data.database_id, "TRACK_SPECULAR");
	if (OBJECT_3D_ID_VALID(specular_id))
	{
		TEXTURE *texture = get_object_3d_texture_ptr_from_id(specular_id);

		set_vb_specular_texture(texture);
		add_texture_to_texture_list(track_data.track_textures, texture);
	}
	track_data.reflection_texture = get_track_3d_texture_from_name("TRACK_REFLECTION");
	track_data.sun_reflection_flare_texture = get_track_3d_texture_from_name("SPECULAR_SPRITE");
	if (track_data.reflection_texture)
		set_vb_reflection_texture(track_data.reflection_texture);
	if (track_data.sun_reflection_flare_texture)
		add_texture_to_texture_list(track_data.horizon_textures, track_data.sun_reflection_flare_texture);
	if (track_data.reflection_texture)
		add_texture_to_texture_list(track_data.track_textures, track_data.reflection_texture);
	{
		TEXTURE *texture = get_object_3d_texture_ptr_from_id(get_track_shadow_texture_id());

		if (texture)
			add_texture_to_texture_list(track_data.track_textures, texture);
	}
	{
		TEXTURE *texture = get_object_3d_texture_ptr_from_id(get_track_headlight_texture_id());

		if (texture)
			add_texture_to_texture_list(track_data.track_textures, texture);
	}
	{
		TEXTURE *texture = get_track_racing_line_texture();

		if (texture)
			add_texture_to_texture_list(track_data.track_textures, texture);
	}
}

// FUNCTION: 0x465160
void preload_track_texture_lists(void)
{
	name_track_texture_lists();
	preload_track_textures();
	track_textures_preloaded = 1;
}

// FUNCTION: 0x465180
int get_track_object_number_of_fragments(object_3d_id_number object)
{
	TRACK_OBJECT_PLACEMENT *placements;
	int count;
	int number_of_placements;
	int number_of_fragments;
	OBJECT_3D_ID_BITS fragment_id = get_object_3d_scene_link_type_id_from_name(track_data.database_id, "FRAGMENT");

	if (!OBJECT_3D_ID_VALID(*(object_3d_id_number *)&fragment_id))
		return 1;
	placements = get_object_3d_scene_links(object);
	number_of_fragments = 0;
	number_of_placements = get_object_3d_number_of_scene_links(object);
	for (count = 0; count < number_of_placements; count++)
	{
		if (OBJECT_3D_IDS_EQUAL(placements[count].sub_object, fragment_id))
			number_of_fragments++;
	}
	if (!number_of_fragments)
		return 1;
	return number_of_fragments;
}

// FUNCTION: 0x465280
TRACK_OBJECT_PLACEMENT *get_track_object_fragment(object_3d_id_number object, int index)
{
	int count;
	OBJECT_3D_ID_BITS fragment_id = get_object_3d_scene_link_type_id_from_name(track_data.database_id, "FRAGMENT");
	int number_of_placements;
	int fragment;
	TRACK_OBJECT_PLACEMENT *placements = get_object_3d_scene_links(object);

	number_of_placements = get_object_3d_number_of_scene_links(object);
	fragment = 0;
	for (count = 0; count < number_of_placements; count++)
	{
		if (OBJECT_3D_IDS_EQUAL(placements[count].sub_object, fragment_id))
		{
			if (index == fragment)
				return &placements[count];
			fragment++;
		}
	}
	return NULL;
}

// FUNCTION: 0x465340
TRACK_BOUNDARY_TYPES get_track_boundary_type(object_3d_id_number *id)
{
	int count;

	for (count = 0; count < track_boundary_table.number_of_types; count++)
	{
		if (OBJECT_3D_ID_NUMBER(track_boundary_table.types[count].id) == OBJECT_3D_ID_NUMBER(*id))
			return track_boundary_table.types[count].type;
	}
	return TRACK_BOUNDARY_DEFAULT;
}

// FUNCTION: 0x465390
void set_track_object_texture_transforms(TRACK_OBJECT_INSTANCE *instance)
{
	int number_of_textures = get_object_3d_number_of_texture_transformations(instance->object);

	if (number_of_textures)
	{
		object_3d_id_number *ids = get_object_3d_texture_transformation_ids(instance->object);
		int count;

		for (count = 0; count < number_of_textures; count++)
		{
			TRACK_TEXTURE_TRANSFORM *transform = get_track_texture_transform_from_id(ids[count]);

			if (transform)
				instance->texture_transforms[count] = &transform->id;
		}
	}
}

// FUNCTION: 0x465410
void preload_track_textures(void)
{
	preload_texture_list(track_data.track_textures, "Track base");
	preload_texture_list(track_data.track_objects_textures, "Track objects");
	preload_texture_list(track_data.track_translucent_textures, "Track translucents");
}

// FUNCTION: 0x465440
void preload_texture_list(TEXTURE_LIST *list, char *name)
{
	int count;

	for (count = 0; count < list->number_of_textures; count++)
	{
		TEXTURE *texture = list->textures[count];
		TEXTURE **address = &texture;		/* not used, but the original's registers need it */

		get_object_3d_texture_has_small_palette(track_data.database_id, texture);
	}
}

// FUNCTION: 0x465480
void insert_track_light_flares(void)
{
	if (track_data.sun_flare_visible)
	{
		VECTOR offset;

		offset.x = track_data.light_flare_direction.x * track_data.far_distance;
		offset.y = track_data.light_flare_direction.y * track_data.far_distance;
		offset.z = track_data.light_flare_direction.z * track_data.far_distance;
		offset.w = track_data.light_flare_direction.w * track_data.far_distance;
		track_data.sun_position.x = visual_3d_vp->position.x - offset.x;
		track_data.sun_position.y = visual_3d_vp->position.y - offset.y;
		track_data.sun_position.z = visual_3d_vp->position.z - offset.z;
		track_data.sun_position.w = 0.0f;
		if (track_data.sun_flare_type != -1)
			add_light_flare(track_data.sun_flare_type, &track_data.sun_position, NULL, track_data.light_flare_colour,
				track_data.sun_flare_size, 0);
	}
}

// FUNCTION: 0x465550
void set_track_light_settings(ENV_3D *env)
{
	set_3d_ambient_light(env, track_data.light_ambient_colour, 1.0f);
	set_3d_main_light_with_vector(env, track_data.light_diffuse_colour, 1.0f, (VECTOR4 *)&track_data.light_direction);
	set_object_3d_track_specular_colour(track_data.light_specular_colour);
	set_3d_active_environment(env);
}

// FUNCTION: 0x465590
struct SCENE_LIGHT *get_track_light_from_position(VECTOR *position)
{
	TRACK_SECTOR *sector = get_track_sector_from_position(position->x, position->z);
	int count;

	if (!sector)
		return NULL;
	if (!sector->light_areas)
		return NULL;
	for (count = 0; count < sector->number_of_light_areas; count++)
	{
		float dot;
		float dz;
		float dx;
		TRACK_LIGHT_AREA *area = &sector->light_areas[count];
		TRACK_LIGHT_TRIANGLE *triangle = area->triangle;
		float nx = triangle->z1 - triangle->z2;
		float nz = triangle->x1 - triangle->x2;

		dx = triangle->x2 - position->x;
		dz = triangle->z2 - position->z;
		dot = dx * nx - dz * nz;
		if (dot < 0.0f)
			continue;
		nx = triangle->z3 - triangle->z1;
		nz = triangle->x3 - triangle->x1;
		dx = triangle->x1 - position->x;
		dz = triangle->z1 - position->z;
		dot = dx * nx - dz * nz;
		if (dot < 0.0f)
			continue;
		nx = triangle->z2 - triangle->z3;
		nz = triangle->x2 - triangle->x3;
		dx = triangle->x3 - position->x;
		dz = triangle->z3 - position->z;
		dot = dx * nx - dz * nz;
		if (dot < 0.0f)
			continue;
		return area->light;
	}
	return NULL;
}

// FUNCTION: 0x465680
void add_texture_to_track_textures(TEXTURE *texture)
{
	add_texture_to_texture_list(track_data.track_textures, texture);
}

// FUNCTION: 0x4656a0
void add_texture_to_mini_horizon_textures(TEXTURE *texture)
{
	add_texture_to_texture_list(track_data.mini_horizon_textures, texture);
}

// FUNCTION: 0x4656c0
void check_track_unused_objects(void)
{
	TRACK_OBJECT_3D_DATABASE *db = get_object_3d_database(track_data.database_id);
	int *object_used = safe_malloc_aligned_memory(track_data.memory_pool, db->number_of_objects * sizeof(int), 0);
	object_3d_id_number id;
	int count;
	int loop;
	int object;

	memset(object_used, 0, db->number_of_objects * sizeof(int));
	object_used[OBJECT_3D_ID_NUMBER(track_data.horizon_id)] = 1;
	object_used[OBJECT_3D_ID_NUMBER(track_data.mini_horizon_id)] = 1;
	object_used[OBJECT_3D_ID_NUMBER(track_data.base_id)] = 1;
	for (count = 0; count < track_data.base_scene->number_of_placements; count++)
		object_used[OBJECT_3D_ID_NUMBER(track_data.base_scene->placements[count].object)] = 1;
	if (track_data.objects_scene)
	{
		object_used[OBJECT_3D_ID_NUMBER(track_data.objects_id)] = 1;
		for (loop = 0; loop < track_data.objects_scene->number_of_placements; loop++)
			object_used[OBJECT_3D_ID_NUMBER(track_data.objects_scene->placements[loop].object)] = 1;
	}
	if (OBJECT_3D_ID_VALID(track_data.animations_id))
	{
		object_used[OBJECT_3D_ID_NUMBER(track_data.animations_id)] = 1;
		for (loop = 0; loop < track_data.animations_scene->number_of_cameras; loop++)
		{
			id = get_object_3d_id_from_name(track_data.database_id, get_object_3d_camera_name_from_id(track_data.animations_scene->cameras[loop].name_id));
			object_used[OBJECT_3D_ID_NUMBER(id)] = 1;
		}
	}
	if (OBJECT_3D_ID_VALID(*(object_3d_id_number *)&track_data.particles.id))
	{
		object_used[OBJECT_3D_ID_NUMBER(*(object_3d_id_number *)&track_data.particles.id)] = 1;
		for (loop = 0; loop < ((TRACK_OBJECT_3D_SCENE *)track_data.particles.scene)->number_of_placements; loop++)
			object_used[OBJECT_3D_ID_NUMBER(((TRACK_OBJECT_3D_SCENE *)track_data.particles.scene)->placements[loop].object)] = 1;
	}
	id = get_object_3d_id_from_name(track_data.database_id, "EFFECTS");
	if (OBJECT_3D_ID_VALID(id))
		object_used[OBJECT_3D_ID_NUMBER(id)] = 1;
	for (object = 0; object < db->number_of_objects; object++)
	{
		if (!object_used[object])
		{
		}
	}
	safe_free(track_data.memory_pool, object_used);
}
