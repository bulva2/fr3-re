/* \modules5\3d\3dobjid.c: finds the things in a 3d object database by name or id, and lists the textures an instance uses.
   Names are FR2's, those of the scene links and the skeletal animations are ours. Original range 0x43cc20-0x43ebbd. */

#include <stddef.h>
#include <string.h>
#include <debug.h>
#include <safemem.h>
#include <files.h>
#include <obj3d.h>

#define MAXIMUM_3D_OBJECT_DATABASES 16
#define MAXIMUM_NUMBER_OF_LISTED_TEXTURES 256

#define SURFACE_SECOND_TEXTURE 0x80
#define SURFACE_THIRD_TEXTURE 0x40

typedef enum
{
	OBJECT_3D_ID_TYPE_DATABASE = 1,
	OBJECT_3D_ID_TYPE_SCENE,
	OBJECT_3D_ID_TYPE_GEOMETRY,
	OBJECT_3D_ID_TYPE_TEXTURE,
	OBJECT_3D_ID_TYPE_SUB_OBJECT,
	OBJECT_3D_ID_TYPE_CAMERA,
	OBJECT_3D_ID_TYPE_LIVERY,
	OBJECT_3D_ID_TYPE_LIGHT,
	OBJECT_3D_ID_TYPE_TEXTURE_TRANSFORM,
	OBJECT_3D_ID_TYPE_SCENE_LINK_TYPE,
	OBJECT_3D_ID_TYPE_BOUNDARY_TYPE,
	OBJECT_3D_ID_TYPE_JOINT,
	OBJECT_3D_ID_TYPE_LOCATOR,
	OBJECT_3D_ID_TYPE_SKELETAL_ANIMATION
} OBJECT_3D_ID_TYPES;

typedef struct
{
	unsigned int database_id : 8;
	unsigned int database_index : 4;
	unsigned int type : 4;
	unsigned int index : 16;
} OBJECT_3D_ID_BITS;

typedef union
{
	object_3d_id_number number;
	OBJECT_3D_ID_BITS bits;
} OBJECT_3D_ID;

#define ID_DATABASE_ID(id) ((*(OBJECT_3D_ID_BITS *)&(id)).database_id)
#define ID_DATABASE_INDEX(id) ((*(OBJECT_3D_ID_BITS *)&(id)).database_index)
#define ID_TYPE(id) ((*(OBJECT_3D_ID_BITS *)&(id)).type)
#define ID_INDEX(id) ((*(OBJECT_3D_ID_BITS *)&(id)).index)
#define READ_INT(ptr) ((ptr) += 4, *(int *)((ptr) - 4))

typedef struct
{
	unsigned short flags;
	unsigned short texture;
} OBJECT_3D_SURFACE;

typedef struct
{
	float minimum[3];
	float maximum[3];
} OBJECT_3D_BOUNDS;

typedef struct
{
	char unknown_0[0x10];
	OBJECT_3D_BOUNDS bounds;
	unsigned short number_of_surfaces;
	unsigned short *indices;
	OBJECT_3D_SURFACE *surfaces;
	float *points;
	unsigned short number_of_translucent_surfaces;
	unsigned short *translucent_indices;
	OBJECT_3D_SURFACE *translucent_surfaces;
	char unknown_44[0x14];
} OBJECT_3D_GEOMETRY;

/* a part of a scene, as loaded; known members only */
typedef struct SUB_OBJECT_DATA
{
	object_3d_id_number geometry_id;
	unsigned char number_of_sub_objects;
	char unknown_5[0x23];
	struct SUB_OBJECT_DATA *sub_objects;
} SUB_OBJECT_DATA;

typedef struct
{
	OBJECT_3D_ID_BITS id;
	void *data;
} SCENE_LOCATOR;

typedef struct
{
	int number_of_lines;
	void *lines;
} SCENE_BOUNDARY;

/* known members only */
typedef struct
{
	object_3d_id_number geometry_id;
	short shadow_geometry;
	short collision_geometry;
	short number_of_scene_links;
	char unknown_a[4];
	unsigned char number_of_texture_liveries;
	unsigned char number_of_texture_transformations;
	char unknown_10;
	unsigned char number_of_approximations;
	unsigned char number_of_lod_thresholds;
	char unknown_13[4];
	unsigned char unknown_17_0 : 6;
	unsigned char has_boundary : 1;
	unsigned char no_hierarchy : 1;
	char unknown_18;
	unsigned char number_of_locators;
	int *texture_liveries;
	void *texture_transformation_ids;
	SCENE_BOUNDARY *boundary;
	int unknown_28[2];
	void *scene_links;
	int unknown_34[4];
	SCENE_LOCATOR *locators;
	int unknown_48[4];
	union
	{
		SUB_OBJECT_DATA *sub_objects;
		object_3d_id_number *geometry_ids;
	} hierarchy;
} OBJECT_3D_SCENE;

typedef struct
{
	unsigned short unknown_0_0 : 12;
	unsigned short has_liveries : 1;
	unsigned short unknown_0_13 : 3;
	unsigned char number_of_liveries;
	unsigned char livery_index;
	int small_palette;
	TEXTURE *texture;
} TEXTURE_INFORMATION;

typedef struct TEXTURE_NAME_HASH
{
	int hash;
	int index;
	struct TEXTURE_NAME_HASH *next;
} TEXTURE_NAME_HASH;

typedef struct
{
	int loaded;
	int id;
	char unknown_8[0x14];
	OBJECT_3D_SCENE *scenes;
	OBJECT_3D_GEOMETRY *geometries;
	char unknown_24[0x54];
	unsigned int number_of_geometries;
	char unknown_7c[0xc];
	char *information;
	char **scene_names;
	char **sub_object_names;
	char **livery_names;
	char **texture_transform_names;
	char **scene_link_type_names;
	char **camera_names;
	char **light_names;
	char **boundary_type_names;
	char **joint_names;
	char **locator_names;
	char **skeletal_animation_names;
	int unknown_b8;
	int number_of_scene_names;
	int number_of_sub_object_names;
	int number_of_livery_names;
	int number_of_texture_transform_names;
	int number_of_scene_link_type_names;
	int number_of_camera_names;
	int number_of_light_names;
	int number_of_boundary_type_names;
	int number_of_joint_names;
	int number_of_locator_names;
	int number_of_skeletal_animation_names;
	int unknown_e8;
	int number_of_palettes;
	int number_of_textures;
	int unknown_f4;
	TEXTURE **textures;
	int unknown_fc;
	TEXTURE_INFORMATION *texture_information;
	void *palettes;
	char **texture_names;
	TEXTURE_NAME_HASH *texture_name_hashes;
	TEXTURE_NAME_HASH **texture_hash_table;
	int unknown_114;
} OBJECT_3D_DATABASE;

typedef struct
{
	int number_of_textures;
	TEXTURE **textures;
} OBJECT_TEXTURES;

/* known members only */
typedef struct
{
	void *parent;
	object_3d_id_number scene_id;
	OBJECT_3D_ID_BITS livery_id;
	char unknown_c[0x70];
	OBJECT_TEXTURES *textures;
	OBJECT_TEXTURES *translucent_textures;
} OBJECT_3D_INSTANCE;

extern OBJECT_3D_DATABASE object_3d_databases_array[MAXIMUM_3D_OBJECT_DATABASES];
extern TEXTURE *current_object_3d_texture;
extern OBJECT_3D_SURFACE current_object_3d_surface_dark_texture;
extern OBJECT_3D_SURFACE current_object_3d_surface_shadow_texture;
extern OBJECT_3D_SURFACE *current_object_3d_surface;

extern OBJECT_3D_DATABASE *get_object_3d_database(object_3d_id_number id);
extern OBJECT_3D_SCENE *get_object_3d_scene_ptr(object_3d_id_number id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(object_3d_id_number id);
extern OBJECT_3D_SURFACE *get_object_3d_next_surface(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern void read_object_3d_surface_header(OBJECT_3D_SURFACE *surface);
extern OBJECT_3D_INSTANCE *construct_3d_object(MEMORY_POOL pool, object_3d_id_number scene_id);

void set_object_3d_texture_livery(OBJECT_3D_INSTANCE *object);
void set_object_3d_translucent_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *obj);
TEXTURE **get_object_3d_opaque_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures);
TEXTURE **get_object_3d_translucent_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures);
void recurse_get_object_3d_opaque_texture_list(SUB_OBJECT_DATA *scene);
void recurse_get_object_3d_translucent_texture_list(SUB_OBJECT_DATA *scene);
void add_object_3d_opaque_geometry_to_texture_list(object_3d_id_number geometry_id);
void add_object_3d_translucent_geometry_to_texture_list(object_3d_id_number geometry_id);
void add_object_3d_texture_to_texture_list(TEXTURE *texture);

int number_of_listed_textures;
TEXTURE *listed_textures[MAXIMUM_NUMBER_OF_LISTED_TEXTURES];

// FUNCTION: 0x43cc20
char *initialise_3d_objects_info(MEMORY_POOL pool, OBJECT_3D_DATABASE *db, char *file_mem)
{
	int total_length;
	int count;
	int offset;
	char *end_of_objects_info = file_mem;

	db->information = file_mem;
	total_length = READ_INT(file_mem);
	end_of_objects_info += total_length;

	db->number_of_scene_names = READ_INT(file_mem);
	db->scene_names = (char **)file_mem;
	file_mem += db->number_of_scene_names * sizeof(char *);

	for (count = 0; count < db->number_of_scene_names; count++)
	{
		offset = (int)db->scene_names[count];
		db->scene_names[count] = db->information + offset;
	}

	db->number_of_sub_object_names = READ_INT(file_mem);
	db->sub_object_names = (char **)file_mem;
	file_mem += db->number_of_sub_object_names * sizeof(char *);

	for (count = 0; count < db->number_of_sub_object_names; count++)
	{
		offset = (int)db->sub_object_names[count];
		db->sub_object_names[count] = db->information + offset;
	}

	db->number_of_camera_names = READ_INT(file_mem);
	db->camera_names = (char **)file_mem;
	file_mem += db->number_of_camera_names * sizeof(char *);

	for (count = 0; count < db->number_of_camera_names; count++)
	{
		offset = (int)db->camera_names[count];
		db->camera_names[count] = db->information + offset;
	}

	db->number_of_livery_names = READ_INT(file_mem);
	db->livery_names = (char **)file_mem;
	file_mem += db->number_of_livery_names * sizeof(char *);

	for (count = 0; count < db->number_of_livery_names; count++)
	{
		offset = (int)db->livery_names[count];
		db->livery_names[count] = db->information + offset;
	}

	db->number_of_texture_transform_names = READ_INT(file_mem);
	db->texture_transform_names = (char **)file_mem;
	file_mem += db->number_of_texture_transform_names * sizeof(char *);

	{
	int i;
	for (i = 0; i < db->number_of_texture_transform_names; i++)
	{
		offset = (int)db->texture_transform_names[i];
		db->texture_transform_names[i] = db->information + offset;
	}
	}

	db->number_of_scene_link_type_names = READ_INT(file_mem);
	db->scene_link_type_names = (char **)file_mem;
	file_mem += sizeof(char *) * db->number_of_scene_link_type_names;

	for (count = 0; count < db->number_of_scene_link_type_names; count++)
	{
		offset = (int)db->scene_link_type_names[count];
		db->scene_link_type_names[count] = db->information + offset;
	}

	db->number_of_light_names = READ_INT(file_mem);
	db->light_names = (char **)file_mem;
	file_mem += sizeof(char *) * db->number_of_light_names;

	for (count = 0; count < db->number_of_light_names; count++)
	{
		offset = (int)db->light_names[count];
		db->light_names[count] = db->information + offset;
	}

	db->number_of_boundary_type_names = READ_INT(file_mem);
	db->boundary_type_names = (char **)file_mem;
	file_mem += db->number_of_boundary_type_names * sizeof(char *);

	for (count = 0; count < db->number_of_boundary_type_names; count++)
	{
		offset = (int)db->boundary_type_names[count];
		db->boundary_type_names[count] = db->information + offset;
	}

	db->number_of_joint_names = READ_INT(file_mem);
	db->joint_names = (char **)file_mem;
	file_mem += db->number_of_joint_names * sizeof(char *);

	for (count = 0; count < db->number_of_joint_names; count++)
	{
		offset = (int)db->joint_names[count];
		db->joint_names[count] = db->information + offset;
	}

	db->number_of_locator_names = READ_INT(file_mem);
	db->locator_names = (char **)file_mem;
	file_mem += db->number_of_locator_names * sizeof(char *);

	for (count = 0; count < db->number_of_locator_names; count++)
	{
		offset = (int)db->locator_names[count];
		db->locator_names[count] = db->information + offset;
	}

	if (file_mem != db->scene_names[0])
	{
		db->number_of_skeletal_animation_names = READ_INT(file_mem);
		db->skeletal_animation_names = (char **)file_mem;

		for (count = 0; count < db->number_of_skeletal_animation_names; count++)
		{
			offset = (int)db->skeletal_animation_names[count];
			db->skeletal_animation_names[count] = db->information + offset;
		}
	}

	end_of_objects_info = (char *)(((unsigned int)end_of_objects_info + 15) & ~15);
	return end_of_objects_info;
}

// FUNCTION: 0x43cfd0
void deinitialise_3d_objects_info(MEMORY_POOL pool, OBJECT_3D_DATABASE *db)
{
	if (db->information)
	{
		free_file_memory(pool, db->information);
		db->information = NULL;
	}

	db->number_of_livery_names = 0;
	db->livery_names = NULL;
	db->number_of_camera_names = 0;
	db->camera_names = NULL;
	db->number_of_sub_object_names = 0;
	db->sub_object_names = NULL;
	db->number_of_scene_names = 0;
	db->scene_names = NULL;
}

// FUNCTION: 0x43d080
int validate_object_3d_id_number(object_3d_id_number id)
{
	OBJECT_3D_DATABASE *db;

	if (!OBJECT_3D_ID_VALID(id))
	{
#line 321 "\modules5\3d\3dobjid.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("object_3d_id invalid: %08x", id);
		return 0;
	}

	if (ID_DATABASE_INDEX(id) > MAXIMUM_3D_OBJECT_DATABASES)
	{
#line 334
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("object_3d_id invalid - database index out of range: %08x", id);
		return 0;
	}

	if (!object_3d_databases_array[ID_DATABASE_INDEX(id)].loaded)
	{
#line 345
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("object_3d_id invalid - database index not loaded: %08x", id);
		return 0;
	}

	if (object_3d_databases_array[ID_DATABASE_INDEX(id)].id != ID_DATABASE_ID(id))
	{
#line 356
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("object_3d_id invalid - database index not valid: %08x", id);
		return 0;
	}

	db = get_object_3d_database(id);

	switch (ID_TYPE(id))
	{
		case OBJECT_3D_ID_TYPE_DATABASE:
			break;

		default:
#line 371
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("object_3d_id invalid - type unknown: %08x", id);
			return 0;

		case OBJECT_3D_ID_TYPE_SCENE:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_scene_names)
			{
#line 391
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - scene index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_GEOMETRY:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_geometries)
			{
#line 403
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - geometry index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_TEXTURE:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_textures)
			{
#line 415
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - texture index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_SUB_OBJECT:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_sub_object_names)
			{
#line 427
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - sub object index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_CAMERA:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_camera_names)
			{
#line 439
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - camera index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_LIVERY:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_livery_names)
			{
#line 451
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - livery index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_LIGHT:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_light_names)
			{
#line 463
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - light index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_TEXTURE_TRANSFORM:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_texture_transform_names)
			{
#line 475
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - texture transform index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_SCENE_LINK_TYPE:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_scene_link_type_names)
			{
#line 487
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - scene link type index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_BOUNDARY_TYPE:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_boundary_type_names)
			{
#line 499
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - boundary type index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_JOINT:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_joint_names)
			{
#line 511
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - joint index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_LOCATOR:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_locator_names)
			{
#line 523
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - locator index out of range: %08x", id);
				return 0;
			}

			break;

		case OBJECT_3D_ID_TYPE_SKELETAL_ANIMATION:
			if (ID_INDEX(id) >= (unsigned int)db->number_of_skeletal_animation_names)
			{
#line 535
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("object_3d_id invalid - skeletal animation index out of range: %08x", id);
				return 0;
			}

			break;

	}

	return 1;
}

// FUNCTION: 0x43d4f0
int get_object_3d_number_of_scenes(object_3d_id_number database_id)
{
	return get_object_3d_database(database_id)->number_of_scene_names;
}

// FUNCTION: 0x43d500
object_3d_id_number get_object_3d_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID object_id;
	int count;

	for (count = 0; count < db->number_of_scene_names; count++)
	{
		if (!stricmp(name, db->scene_names[count]))
		{
			object_id.number = database_id;
			object_id.bits.type = OBJECT_3D_ID_TYPE_SCENE;
			object_id.bits.index = count;
			return object_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43d580
char *get_object_3d_name_from_id(object_3d_id_number id)
{
	return get_object_3d_database(id)->scene_names[ID_INDEX(id)];
}

// FUNCTION: 0x43d5a0
int get_object_3d_number_of_scene_links(object_3d_id_number scene_id)
{
	return get_object_3d_scene_ptr(scene_id)->number_of_scene_links;
}

// FUNCTION: 0x43d5b0
void *get_object_3d_scene_links(object_3d_id_number scene_id)
{
	return get_object_3d_scene_ptr(scene_id)->scene_links;
}

// FUNCTION: 0x43d5c0
object_3d_id_number get_object_3d_sub_object_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID sub_object_id;
	int count;

	sub_object_id.number = database_id;
	sub_object_id.bits.type = OBJECT_3D_ID_TYPE_SUB_OBJECT;

	for (count = 0; count < db->number_of_sub_object_names; count++)
	{
		if (!stricmp(name, db->sub_object_names[count]))
		{
			sub_object_id.bits.index = count;
			return sub_object_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43d650
object_3d_id_number get_object_3d_texture_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_ID texture_id;
	int letter;
	int hash_index;
	int hash;
	int length;
	TEXTURE_NAME_HASH *entry;
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);

	texture_id.number = database_id;
	texture_id.bits.type = OBJECT_3D_ID_TYPE_TEXTURE;
	length = strlen(name);
	hash = length;

	for (letter = 0; letter < length; letter++)
	{
		hash += (int)(unsigned char)name[letter];
		hash <<= 1;
	}

	hash_index = hash & 0xff;
	entry = db->texture_hash_table[hash_index];

	while (entry)
	{
		if (entry->hash == hash && !stricmp(db->texture_names[entry->index], name))
		{
			texture_id.bits.index = entry->index;
			return texture_id.number;
		}

		entry = entry->next;
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43d710
TEXTURE *get_object_3d_texture_ptr_from_id(object_3d_id_number texture_id)
{
	if (!OBJECT_3D_ID_VALID(texture_id))
		return NULL;

	return get_object_3d_database(texture_id)->textures[ID_INDEX(texture_id)];
}

// FUNCTION: 0x43d760
TEXTURE *get_object_3d_texture_from_name(object_3d_id_number database_id, char *texture_name)
{
	TEXTURE *texture = NULL;
	object_3d_id_number id = get_object_3d_texture_id_from_name(database_id, texture_name);

	if (OBJECT_3D_ID_VALID(id))
		texture = get_object_3d_texture_ptr_from_id(id);

	return texture;
}

// FUNCTION: 0x43d7c0
char *get_object_3d_texture_name_from_id(object_3d_id_number texture_id)
{
	int index = ID_INDEX(texture_id);
	OBJECT_3D_DATABASE *db = get_object_3d_database(texture_id);

	if (index >= 0 && index < db->number_of_textures)
		return db->texture_names[index];

	return NULL;
}

// FUNCTION: 0x43d7f0
char *get_object_3d_texture_name_from_texture_ptr(TEXTURE *texture)
{
	int db_index;
	int texture_index;

	for (db_index = 0; db_index < MAXIMUM_3D_OBJECT_DATABASES; db_index++)
	{
		if (object_3d_databases_array[db_index].loaded)
		{
			OBJECT_3D_DATABASE *db = &object_3d_databases_array[db_index];

			for (texture_index = 0; texture_index < db->number_of_textures; texture_index++)
			{
				if (db->textures[texture_index] == texture)
					return db->texture_names[texture_index];
			}
		}
	}

	return NULL;
}

// FUNCTION: 0x43d860
object_3d_id_number get_object_3d_texture_id_from_texture_ptr(TEXTURE *texture)
{
	int db_index;
	OBJECT_3D_ID id;
	int texture_index;

	id.number = INVALID_OBJECT_3D_ID;

	for (db_index = 0; db_index < MAXIMUM_3D_OBJECT_DATABASES; db_index++)
	{
		if (object_3d_databases_array[db_index].loaded)
		{
			OBJECT_3D_DATABASE *db = &object_3d_databases_array[db_index];

			for (texture_index = 0; texture_index < db->number_of_textures; texture_index++)
			{
				if (db->textures[texture_index] == texture)
				{
					id.bits.database_id = db->id;
					id.bits.database_index = db_index;
					id.bits.type = OBJECT_3D_ID_TYPE_TEXTURE;
					id.bits.index = texture_index;
					return id.number;
				}
			}
		}
	}

	return id.number;
}

// FUNCTION: 0x43d920
object_3d_id_number get_object_3d_livery_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID livery_id;
	int count;

	livery_id.number = database_id;

	for (count = 0; count < db->number_of_livery_names; count++)
	{
		if (!stricmp(name, db->livery_names[count]))
		{
			livery_id.bits.type = OBJECT_3D_ID_TYPE_LIVERY;
			livery_id.bits.index = count;
			return livery_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43d9b0
int get_object_3d_scene_references_livery_id(object_3d_id_number scene_id, object_3d_id_number livery_id)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(scene_id);
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);
	int livery_index = ID_INDEX(livery_id);
	int count;

	for (count = 0; count < scene->number_of_texture_liveries; count++)
	{
		int texture_index = scene->texture_liveries[count];
		int index;

		for (index = 0; index <= db->texture_information[texture_index].number_of_liveries; index++)
		{
			if (db->texture_information[texture_index + index].livery_index == livery_index)
				return 1;
		}
	}

	return 0;
}

// FUNCTION: 0x43da60
object_3d_id_number get_object_3d_texture_transform_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID texture_transform_id;
	int count;

	texture_transform_id.number = database_id;

	for (count = 0; count < db->number_of_texture_transform_names; count++)
	{
		if (!stricmp(name, db->texture_transform_names[count]))
		{
			texture_transform_id.bits.type = OBJECT_3D_ID_TYPE_TEXTURE_TRANSFORM;
			texture_transform_id.bits.index = count;
			return texture_transform_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43daf0
char *get_object_3d_texture_transform_name_from_id(object_3d_id_number id)
{
	return get_object_3d_database(id)->texture_transform_names[ID_INDEX(id)];
}

// FUNCTION: 0x43db10
object_3d_id_number get_object_3d_scene_link_type_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID scene_link_type_id;
	int count;

	scene_link_type_id.number = database_id;

	for (count = 0; count < db->number_of_scene_link_type_names; count++)
	{
		if (!stricmp(name, db->scene_link_type_names[count]))
		{
			scene_link_type_id.bits.type = OBJECT_3D_ID_TYPE_SCENE_LINK_TYPE;
			scene_link_type_id.bits.index = count;
			return scene_link_type_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43dba0
object_3d_id_number get_object_3d_camera_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID camera_id;
	int count;

	camera_id.number = database_id;

	for (count = 0; count < db->number_of_camera_names; count++)
	{
		if (!stricmp(name, db->camera_names[count]))
		{
			camera_id.bits.type = OBJECT_3D_ID_TYPE_CAMERA;
			camera_id.bits.index = count;
			return camera_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43dc30
char *get_object_3d_camera_name_from_id(object_3d_id_number camera_id)
{
	int index = ID_INDEX(camera_id);
	OBJECT_3D_DATABASE *db = get_object_3d_database(camera_id);

	if (index >= 0 && index < db->number_of_camera_names)
		return db->camera_names[index];

	return NULL;
}

// FUNCTION: 0x43dc60
object_3d_id_number get_object_3d_light_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID light_id;
	int count;

	light_id.number = database_id;

	for (count = 0; count < db->number_of_light_names; count++)
	{
		if (!stricmp(name, db->light_names[count]))
		{
			light_id.bits.type = OBJECT_3D_ID_TYPE_LIGHT;
			light_id.bits.index = count;
			return light_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43dcf0
object_3d_id_number get_object_3d_joint_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID joint_id;
	int count;

	joint_id.number = database_id;

	for (count = 0; count < db->number_of_joint_names; count++)
	{
		if (!stricmp(name, db->joint_names[count]))
		{
			joint_id.bits.type = OBJECT_3D_ID_TYPE_JOINT;
			joint_id.bits.index = count;
			return joint_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43dd80
object_3d_id_number get_object_3d_locator_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID locator_id;
	int count;

	locator_id.number = database_id;

	for (count = 0; count < db->number_of_locator_names; count++)
	{
		if (!stricmp(name, db->locator_names[count]))
		{
			locator_id.bits.type = OBJECT_3D_ID_TYPE_LOCATOR;
			locator_id.bits.index = count;
			return locator_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43de10
object_3d_id_number get_object_3d_skeletal_animation_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID skeletal_animation_id;
	int count;

	skeletal_animation_id.number = database_id;
	skeletal_animation_id.bits.type = OBJECT_3D_ID_TYPE_SKELETAL_ANIMATION;

	for (count = 0; count < db->number_of_sub_object_names; count++)
	{
		if (!stricmp(name, db->skeletal_animation_names[count]))
		{
			skeletal_animation_id.bits.index = count;
			return skeletal_animation_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43dea0
int get_object_3d_number_of_locators(object_3d_id_number scene_id, object_3d_id_number id)
{
	OBJECT_3D_ID_BITS locator_id = *(OBJECT_3D_ID_BITS *)&id;
	OBJECT_3D_SCENE *scene;
	int count;
	int number_of_locators;
	scene = get_object_3d_scene_ptr(scene_id);

	number_of_locators = 0;
	for (count = 0; count < scene->number_of_locators; count++)
	{
		if (scene->locators[count].id.database_id == locator_id.database_id && scene->locators[count].id.database_index == locator_id.database_index
			&& scene->locators[count].id.type == locator_id.type && scene->locators[count].id.index == locator_id.index)
			number_of_locators++;
	}

	return number_of_locators;
}

// FUNCTION: 0x43df40
OBJECT_3D_ID_BITS get_object_3d_locator(object_3d_id_number scene_id, OBJECT_3D_ID_BITS locator_id, int number)
{
	OBJECT_3D_SCENE *scene;
	OBJECT_3D_ID_BITS invalid_id = { 0xff, 0xf, 0xf, 0xffff };
	int count;
	int number_of_locators;
	scene = get_object_3d_scene_ptr(scene_id);

	number_of_locators = 0;
	for (count = 0; count < scene->number_of_locators; count++)
	{
		SCENE_LOCATOR *id_of = &scene->locators[count];

		if (id_of->id.database_id == locator_id.database_id && id_of->id.database_index == locator_id.database_index
			&& id_of->id.type == locator_id.type && id_of->id.index == locator_id.index)
		{
			if (number_of_locators == number)
				return *(OBJECT_3D_ID_BITS *)&scene->locators[count].data;

			number_of_locators++;
		}
	}

	return invalid_id;
}

// FUNCTION: 0x43dff0
object_3d_id_number get_object_3d_shadow_geometry_id_from_scene_id(object_3d_id_number scene_id)
{
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);
	OBJECT_3D_ID id;

	id.number = scene_id;
	id.bits.type = OBJECT_3D_ID_TYPE_GEOMETRY;
	id.bits.index = scene->shadow_geometry;
	return id.number;
}

// FUNCTION: 0x43e020
object_3d_id_number get_object_3d_boundary_type_id_from_name(object_3d_id_number database_id, char *name)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(database_id);
	OBJECT_3D_ID boundary_type_id;
	int count;

	for (count = 0; count < db->number_of_boundary_type_names; count++)
	{
		if (!stricmp(name, db->boundary_type_names[count]))
		{
			boundary_type_id.number = database_id;
			boundary_type_id.bits.type = OBJECT_3D_ID_TYPE_BOUNDARY_TYPE;
			boundary_type_id.bits.index = count;
			return boundary_type_id.number;
		}
	}

	return INVALID_OBJECT_3D_ID;
}

// FUNCTION: 0x43e0a0
char *get_object_3d_boundary_type_name_from_id(object_3d_id_number id)
{
	return get_object_3d_database(id)->boundary_type_names[ID_INDEX(id)];
}

// FUNCTION: 0x43e0c0
int get_object_3d_number_of_texture_transformations(object_3d_id_number scene_id)
{
	return get_object_3d_scene_ptr(scene_id)->number_of_texture_transformations;
}

// FUNCTION: 0x43e0d0
void *get_object_3d_texture_transformation_ids(object_3d_id_number scene_id)
{
	return get_object_3d_scene_ptr(scene_id)->texture_transformation_ids;
}

// FUNCTION: 0x43e0e0
OBJECT_3D_INSTANCE *construct_3d_object_by_name(MEMORY_POOL pool, object_3d_id_number database_id, char *name)
{
	object_3d_id_number scene_id = get_object_3d_id_from_name(database_id, name);

	if (scene_id & 0xffff0000)
		return construct_3d_object(pool, scene_id);

#line 1851 "\modules5\3d\3dobjid.c"
	set_error_location(__FILE__, __LINE__, 0);
	error_printf("Unable to construct object: %s", name);
	return NULL;
}

// FUNCTION: 0x43e130
void set_object_3d_texture_livery(OBJECT_3D_INSTANCE *object)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(object->scene_id);
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(object->scene_id);
	int livery_index = object->livery_id.index;
	int count;

	for (count = 0; count < scene->number_of_texture_liveries; count++)
	{
		int texture_index = scene->texture_liveries[count];

		if (db->texture_information[texture_index].has_liveries && db->texture_information[texture_index].number_of_liveries)
		{
			int index;

			for (index = 0; index <= db->texture_information[texture_index].number_of_liveries; index++)
			{
				if (db->texture_information[texture_index + index].livery_index == livery_index)
				{
					db->textures[texture_index] = db->texture_information[texture_index + index].texture;
					break;
				}
			}
		}
	}
}

// FUNCTION: 0x43e200
OBJECT_3D_BOUNDS *get_object_3d_collision_bounds(object_3d_id_number scene_id)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(scene_id);
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (!scene)
		return NULL;

	if (scene->collision_geometry)
		return &db->geometries[scene->collision_geometry].bounds;

	if (scene->shadow_geometry)
		return &db->geometries[scene->shadow_geometry].bounds;

	return get_object_3d_bounding_box(scene_id);
}

// FUNCTION: 0x43e260
OBJECT_3D_BOUNDS *get_object_3d_shadow_bounds(object_3d_id_number scene_id)
{
	OBJECT_3D_DATABASE *db = get_object_3d_database(scene_id);
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (scene && scene->shadow_geometry)
		return &db->geometries[scene->shadow_geometry].bounds;

	return NULL;
}

// FUNCTION: 0x43e2b0
int get_object_3d_number_of_boundary_lines(object_3d_id_number scene_id)
{
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (scene && scene->has_boundary)
		return scene->boundary->number_of_lines;

	return 0;
}

// FUNCTION: 0x43e2d0
void *get_object_3d_boundary_lines(object_3d_id_number scene_id)
{
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(scene_id);

	if (scene && scene->has_boundary)
		return scene->boundary->lines;

	return NULL;
}

// FUNCTION: 0x43e2f0
void set_object_3d_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *obj)
{
	OBJECT_3D_SCENE *scene;
	int count;
	int number_of_textures;

	set_object_3d_texture_livery(obj);
	scene = get_object_3d_scene_ptr(obj->scene_id);

	if (scene->number_of_lod_thresholds)
	{
		obj->textures = safe_malloc_aligned_memory(pool, scene->number_of_lod_thresholds * sizeof(OBJECT_TEXTURES), 0);

		for (count = 0; count < scene->number_of_lod_thresholds; count++)
		{
			number_of_listed_textures = 0;

			if (scene->no_hierarchy)
				add_object_3d_opaque_geometry_to_texture_list(scene->hierarchy.geometry_ids[count]);
			else
				recurse_get_object_3d_opaque_texture_list(&scene->hierarchy.sub_objects[count]);

			obj->textures[count].number_of_textures = number_of_listed_textures;

			if (number_of_listed_textures)
			{
				obj->textures[count].textures = safe_malloc_aligned_memory(pool, number_of_listed_textures * sizeof(TEXTURE *), 0);
				memcpy(obj->textures[count].textures, listed_textures, number_of_listed_textures * sizeof(TEXTURE *));
			}
			else
				obj->textures[count].textures = NULL;
		}
	}
	else
	{
		number_of_listed_textures = 0;
		get_object_3d_opaque_texture_list(obj, obj->scene_id, &number_of_textures);
		obj->textures = safe_malloc_aligned_memory(pool, sizeof(OBJECT_TEXTURES), 0);
		obj->textures->number_of_textures = number_of_listed_textures;

		if (number_of_listed_textures)
		{
			obj->textures->textures = safe_malloc_aligned_memory(pool, number_of_listed_textures * sizeof(TEXTURE *), 0);
			memcpy(obj->textures->textures, listed_textures, number_of_listed_textures * sizeof(TEXTURE *));
		}
		else
			obj->textures->textures = NULL;
	}

	set_object_3d_translucent_texture_cache_information(pool, obj);
}

// FUNCTION: 0x43e4e0
void set_object_3d_translucent_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *obj)
{
	OBJECT_3D_SCENE *scene;
	int number_of_textures;
	int count;

	set_object_3d_texture_livery(obj);
	scene = get_object_3d_scene_ptr(obj->scene_id);

	if (scene->number_of_lod_thresholds)
	{
		int recorded_texture_cache = 0;

		obj->translucent_textures = safe_malloc_aligned_memory(pool, scene->number_of_lod_thresholds * sizeof(OBJECT_TEXTURES), 0);

		for (count = 0; count < scene->number_of_lod_thresholds; count++)
		{
			number_of_listed_textures = 0;

			if (scene->no_hierarchy)
				add_object_3d_translucent_geometry_to_texture_list(scene->hierarchy.geometry_ids[count]);
			else
				recurse_get_object_3d_translucent_texture_list(&scene->hierarchy.sub_objects[count]);

			obj->translucent_textures[count].number_of_textures = number_of_listed_textures;

			if (number_of_listed_textures)
			{
				obj->translucent_textures[count].textures = safe_malloc_aligned_memory(pool, number_of_listed_textures * sizeof(TEXTURE *), 0);
				memcpy(obj->translucent_textures[count].textures, listed_textures, number_of_listed_textures * sizeof(TEXTURE *));
				recorded_texture_cache = 1;
			}
			else
				obj->translucent_textures[count].textures = NULL;
		}

		if (!recorded_texture_cache)
		{
			safe_free(pool, obj->translucent_textures);
			obj->translucent_textures = NULL;
		}
	}
	else
	{
		number_of_listed_textures = 0;
		get_object_3d_translucent_texture_list(obj, obj->scene_id, &number_of_textures);

		if (number_of_listed_textures)
		{
			obj->translucent_textures = safe_malloc_aligned_memory(pool, sizeof(OBJECT_TEXTURES), 0);
			obj->translucent_textures->number_of_textures = number_of_listed_textures;

			if (number_of_listed_textures)
			{
				obj->translucent_textures->textures = safe_malloc_aligned_memory(pool, number_of_listed_textures * sizeof(TEXTURE *), 0);
				memcpy(obj->translucent_textures->textures, listed_textures, number_of_listed_textures * sizeof(TEXTURE *));
			}
			else
				obj->translucent_textures->textures = NULL;
		}
	}
}

// FUNCTION: 0x43e710
void destroy_object_3d_texture_cache_information(MEMORY_POOL pool, OBJECT_3D_INSTANCE *obj)
{
	OBJECT_3D_SCENE *scene = get_object_3d_scene_ptr(obj->scene_id);
	int count;

	if (obj->textures)
	{
		if (scene->number_of_lod_thresholds)
		{
			for (count = 0; count < scene->number_of_lod_thresholds; count++)
			{
				if (obj->textures[count].textures)
					safe_free(pool, obj->textures[count].textures);
			}
		}
		else if (obj->textures->textures)
			safe_free(pool, obj->textures->textures);

		safe_free(pool, obj->textures);
		obj->textures = NULL;
	}

	if (obj->translucent_textures)
	{
		if (scene->number_of_lod_thresholds)
		{
			for (count = 0; count < scene->number_of_lod_thresholds; count++)
			{
				if (obj->translucent_textures[count].textures)
					safe_free(pool, obj->translucent_textures[count].textures);
			}
		}
		else if (obj->translucent_textures->textures)
			safe_free(pool, obj->translucent_textures->textures);

		safe_free(pool, obj->translucent_textures);
		obj->translucent_textures = NULL;
	}
}

// FUNCTION: 0x43e800
TEXTURE **get_object_3d_opaque_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures)
{
	OBJECT_3D_SCENE *scene;
	int count;

	number_of_listed_textures = 0;

	if (obj)
	{
		scene = get_object_3d_scene_ptr(obj->scene_id);
		set_object_3d_texture_livery(obj);
	}
	else
		scene = get_object_3d_scene_ptr(scene_id);

	if (scene->no_hierarchy)
	{
		for (count = 0; count < scene->number_of_approximations; count++)
			add_object_3d_opaque_geometry_to_texture_list(scene->hierarchy.geometry_ids[count]);
	}
	else
	{
		add_object_3d_opaque_geometry_to_texture_list(scene->geometry_id);

		for (count = 0; count < scene->number_of_approximations; count++)
			recurse_get_object_3d_opaque_texture_list(&scene->hierarchy.sub_objects[count]);
	}

	*number_of_textures = number_of_listed_textures;
	return listed_textures;
}

// FUNCTION: 0x43e890
TEXTURE **get_object_3d_translucent_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures)
{
	OBJECT_3D_SCENE *scene;
	int count;

	number_of_listed_textures = 0;

	if (obj)
	{
		scene = get_object_3d_scene_ptr(obj->scene_id);
		set_object_3d_texture_livery(obj);
	}
	else
		scene = get_object_3d_scene_ptr(scene_id);

	if (scene->no_hierarchy)
	{
		for (count = 0; count < scene->number_of_approximations; count++)
			add_object_3d_translucent_geometry_to_texture_list(scene->hierarchy.geometry_ids[count]);
	}
	else
	{
		add_object_3d_translucent_geometry_to_texture_list(scene->geometry_id);

		for (count = 0; count < scene->number_of_approximations; count++)
			recurse_get_object_3d_translucent_texture_list(&scene->hierarchy.sub_objects[count]);
	}

	*number_of_textures = number_of_listed_textures;
	return listed_textures;
}

// FUNCTION: 0x43e920
TEXTURE **get_object_3d_shadow_texture_list(OBJECT_3D_INSTANCE *obj, object_3d_id_number scene_id, int *number_of_textures)
{
	object_3d_id_number shadow_id;

	number_of_listed_textures = 0;

	if (obj)
		shadow_id = get_object_3d_shadow_geometry_id_from_scene_id(obj->scene_id);
	else
		shadow_id = get_object_3d_shadow_geometry_id_from_scene_id(scene_id);

	add_object_3d_opaque_geometry_to_texture_list(shadow_id);
	add_object_3d_translucent_geometry_to_texture_list(shadow_id);
	*number_of_textures = number_of_listed_textures;
	return listed_textures;
}

// FUNCTION: 0x43e960
void recurse_get_object_3d_opaque_texture_list(SUB_OBJECT_DATA *scene)
{
	int count;

	add_object_3d_opaque_geometry_to_texture_list(scene->geometry_id);

	for (count = 0; count < scene->number_of_sub_objects; count++)
		recurse_get_object_3d_opaque_texture_list(&scene->sub_objects[count]);
}

// FUNCTION: 0x43e9a0
void recurse_get_object_3d_translucent_texture_list(SUB_OBJECT_DATA *scene)
{
	int count;

	add_object_3d_translucent_geometry_to_texture_list(scene->geometry_id);

	for (count = 0; count < scene->number_of_sub_objects; count++)
		recurse_get_object_3d_translucent_texture_list(&scene->sub_objects[count]);
}

// FUNCTION: 0x43e9e0
void add_object_3d_opaque_geometry_to_texture_list(object_3d_id_number geometry_id)
{
	OBJECT_3D_GEOMETRY *geometry = get_object_3d_geometry_ptr(geometry_id);

	if (geometry)
	{
		OBJECT_3D_DATABASE *db = get_object_3d_database(geometry_id);
		int surfaces_left = geometry->number_of_surfaces;

		current_object_3d_surface = geometry->surfaces;

		while (surfaces_left > 0)
		{
			read_object_3d_surface_header(current_object_3d_surface);

			if (current_object_3d_surface->texture != 0xffff)
			{
				current_object_3d_texture = db->textures[current_object_3d_surface->texture];
				add_object_3d_texture_to_texture_list(current_object_3d_texture);
			}

			if (current_object_3d_surface->flags & SURFACE_SECOND_TEXTURE)
			{
				current_object_3d_texture = db->textures[current_object_3d_surface_dark_texture.texture];
				add_object_3d_texture_to_texture_list(current_object_3d_texture);
			}

			if (current_object_3d_surface->flags & SURFACE_THIRD_TEXTURE)
			{
				current_object_3d_texture = db->textures[current_object_3d_surface_shadow_texture.texture];
				add_object_3d_texture_to_texture_list(current_object_3d_texture);
			}

			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			surfaces_left--;
		}
	}
}

// FUNCTION: 0x43eab0
void add_object_3d_translucent_geometry_to_texture_list(object_3d_id_number geometry_id)
{
	OBJECT_3D_GEOMETRY *geometry = get_object_3d_geometry_ptr(geometry_id);

	if (geometry)
	{
		OBJECT_3D_DATABASE *db = get_object_3d_database(geometry_id);
		int surfaces_left = geometry->number_of_translucent_surfaces;

		current_object_3d_surface = geometry->translucent_surfaces;

		while (surfaces_left > 0)
		{
			read_object_3d_surface_header(current_object_3d_surface);

			if (current_object_3d_surface->texture != 0xffff)
			{
				current_object_3d_texture = db->textures[current_object_3d_surface->texture];
				add_object_3d_texture_to_texture_list(current_object_3d_texture);
			}

			if (current_object_3d_surface->flags & SURFACE_SECOND_TEXTURE)
			{
				current_object_3d_texture = db->textures[current_object_3d_surface_dark_texture.texture];
				add_object_3d_texture_to_texture_list(current_object_3d_texture);
			}

			if (current_object_3d_surface->flags & SURFACE_THIRD_TEXTURE)
			{
				current_object_3d_texture = db->textures[current_object_3d_surface_shadow_texture.texture];
				add_object_3d_texture_to_texture_list(current_object_3d_texture);
			}

			current_object_3d_surface = get_object_3d_next_surface(current_object_3d_surface);
			surfaces_left--;
		}
	}
}

// FUNCTION: 0x43eb80
void add_object_3d_texture_to_texture_list(TEXTURE *texture)
{
	int count;

	if (!texture)
		return;

	for (count = 0; count < number_of_listed_textures; count++)
	{
		if (listed_textures[count] == texture)
			return;
	}

	listed_textures[number_of_listed_textures] = texture;
	number_of_listed_textures++;
}
