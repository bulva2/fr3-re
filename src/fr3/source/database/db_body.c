/* \fr3\source\database\db_body.c - body database, read from cars\bodydata. Original range 0x51df00-0x51ee45.
   Names and struct fields from FR2's db_body.c where it has them (DATABASE_BODY_STRUCT, PHYSICS_POINT_MASS,
   PHYSICS_AEROFOIL, COLLISION_SPHERE_STRUCT); FR3 packs the struct differently and adds object 3d ids. */

#include <math.h>
#include "database.h"

#pragma intrinsic(sqrt, fabs)

#define BODY_MEMORY_POOL 8
#define MAX_DATABASE_POINT_MASSES 1650
#define MAX_DATABASE_SPHERES 660
#define NUMBER_OF_MASS_TYPES 8
#define NUMBER_OF_AEROFOIL_TYPES 14

typedef struct
{
	float x;
	float y;
	float z;
	float w;
} VECTOR;

/* FR3's object ids are packed bitfields (as in db_mat.c); field names ours */
typedef struct
{
	unsigned int database : 8;
	unsigned int type : 4;
	unsigned int scene : 4;
	unsigned int number : 16;
} OBJECT_3D_ID;

typedef struct PHYSICS_POINT_MASS_STRUCT
{
	int type;
	VECTOR position;
	float mass;
	struct PHYSICS_POINT_MASS_STRUCT *next;
} PHYSICS_POINT_MASS;

typedef struct PHYSICS_AEROFOIL_STRUCT
{
	int type;
	float area;
	VECTOR normal;
	VECTOR original_tl_position;
	VECTOR original_tr_position;
	VECTOR tl_position;
	VECTOR tr_position;
	VECTOR br_position;
	VECTOR bl_position;
	struct PHYSICS_AEROFOIL_STRUCT *next;
} PHYSICS_AEROFOIL;

typedef struct COLLISION_SPHERE_STRUCT
{
	VECTOR position;
	float radius;
	struct COLLISION_SPHERE_STRUCT *next;
} COLLISION_SPHERE;

typedef struct DATABASE_BODY_STRUCT
{
	char generic_body_flag;
	char name[DATABASE_NAME_LENGTH];
	struct DATABASE_BODY_STRUCT *inherit_data;
	char open_top;
	PHYSICS_POINT_MASS *point_mass_list;
	PHYSICS_AEROFOIL *aerofoil_list;
	COLLISION_SPHERE *collision_sphere_list;
	float bumper_height[3];
	float fuel_tank_capacity;
	float model_cd_factor;
	float model_downforce_factor;
	float overall_mass;
	float mass_scaling_factor;
	VECTOR dimensions;
	char object_3d_shape_name[DATABASE_NAME_LENGTH];
	OBJECT_3D_ID database_id;
	OBJECT_3D_ID sub_object_id;
} DATABASE_BODY_STRUCT;

typedef DATABASE_BODY_STRUCT DATABASE_BODY;

extern char *mass_type_names[];
extern char *mounting_type_names[];
extern void *get_game_memory_pool(int pool);
extern void *safe_malloc_aligned_memory(void *pool, int size, int align);
extern void safe_free(void *pool, void *memory);
extern void func_4f8020(const char *format, ...);
extern void vector_xyz_normalise_function(VECTOR *result, VECTOR *vector);
extern float vector_xyz_magnitude(VECTOR *vector);
extern void vector_xyz_cross_product_function(VECTOR *result, VECTOR *a, VECTOR *b);
extern OBJECT_3D_ID get_object_3d_sub_object_id_from_name(int database_id, char *name);
extern float *func_43e200(int object);
extern float func_43f150(OBJECT_3D_ID id);

void destroy_body_database_element(void *body_data_ptr);
void copy_body_data(DATABASE_BODY *current_body, DATABASE_BODY *inherit_body);
DATABASE_BODY *get_database_body_data(char *name);
void calculate_body_dimensions_from_collision_spheres(DATABASE_BODY *body_data);

LINKED_LIST *new_body_database = NULL;
int next_free_point_mass = 0;
PHYSICS_POINT_MASS *database_point_mass = NULL;
int next_free_sphere = 0;
COLLISION_SPHERE *database_sphere = NULL;

// FUNCTION: 0x51df00
void initialise_body_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	int tag;
	DATABASE_BODY *current_body;
	float x;
	float y;
	float z;
	int index;
	char inherit_name[DATABASE_NAME_LENGTH];
	LINKED_LIST_ELEMENT *new_element;
	DATABASE_BODY *inherit_body;
	char name[DATABASE_NAME_LENGTH];
	PHYSICS_AEROFOIL *new_aerofoil;
	PHYSICS_POINT_MASS *new_mass;
	COLLISION_SPHERE *last_sphere;
	COLLISION_SPHERE *new_sphere;

	next_free_point_mass = 0;
	database_point_mass = safe_malloc_aligned_memory(get_game_memory_pool(BODY_MEMORY_POOL),
		MAX_DATABASE_POINT_MASSES * sizeof(PHYSICS_POINT_MASS), 0);
	memset(database_point_mass, 0, MAX_DATABASE_POINT_MASSES * sizeof(PHYSICS_POINT_MASS));
	next_free_sphere = 0;
	database_sphere = safe_malloc_aligned_memory(get_game_memory_pool(BODY_MEMORY_POOL),
		MAX_DATABASE_SPHERES * sizeof(COLLISION_SPHERE), 0);
	memset(database_sphere, 0, MAX_DATABASE_SPHERES * sizeof(COLLISION_SPHERE));
	new_body_database = create_linked_list("Body Database", sizeof(DATABASE_BODY), destroy_body_database_element,
		0, 0, 0, 0);
	index = 0;
	current_body = NULL;
	file_ptr = load_game_tag_memory_file(BODY_MEMORY_POOL, "cars\\bodydata", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->size)
	{
		while (1)
		{
			tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				case FILE_TAG_AEROFOIL:
				{
					VECTOR across;
					VECTOR down;
					float left_height;
					float right_height;
					float width;
					float depth;

					new_aerofoil = safe_malloc_aligned_memory(get_game_memory_pool(BODY_MEMORY_POOL),
						sizeof(PHYSICS_AEROFOIL), 0);
					memset(new_aerofoil, 0, sizeof(PHYSICS_AEROFOIL));
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					new_aerofoil->type = get_next_file_enum(file_ptr, mounting_type_names, NUMBER_OF_AEROFOIL_TYPES);
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					new_aerofoil->tl_position.x = x;
					new_aerofoil->tl_position.y = y;
					new_aerofoil->tl_position.z = z;
					new_aerofoil->tl_position.w = 0.0f;
					new_aerofoil->original_tl_position = new_aerofoil->tl_position;
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					new_aerofoil->tr_position.x = x;
					new_aerofoil->tr_position.y = y;
					new_aerofoil->tr_position.z = z;
					new_aerofoil->tr_position.w = 0.0f;
					new_aerofoil->original_tr_position = new_aerofoil->tr_position;
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					new_aerofoil->br_position.x = x;
					new_aerofoil->br_position.y = y;
					new_aerofoil->br_position.z = z;
					new_aerofoil->br_position.w = 0.0f;
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					new_aerofoil->bl_position.x = x;
					new_aerofoil->bl_position.y = y;
					new_aerofoil->bl_position.z = z;
					new_aerofoil->bl_position.w = 0.0f;
					across.x = new_aerofoil->tr_position.x - new_aerofoil->tl_position.x;
					across.y = new_aerofoil->tr_position.y - new_aerofoil->tl_position.y;
					across.z = new_aerofoil->tr_position.z - new_aerofoil->tl_position.z;
					across.w = new_aerofoil->tr_position.w - new_aerofoil->tl_position.w;
					vector_xyz_normalise_function(&across, &across);
					down.x = new_aerofoil->bl_position.x - new_aerofoil->tl_position.x;
					down.y = new_aerofoil->bl_position.y - new_aerofoil->tl_position.y;
					down.z = new_aerofoil->bl_position.z - new_aerofoil->tl_position.z;
					down.w = new_aerofoil->bl_position.w - new_aerofoil->tl_position.w;
					vector_xyz_normalise_function(&down, &down);
					vector_xyz_cross_product_function(&new_aerofoil->normal, &across, &down);
					down.x = new_aerofoil->bl_position.x - new_aerofoil->tl_position.x;
					down.y = new_aerofoil->bl_position.y - new_aerofoil->tl_position.y;
					down.z = new_aerofoil->bl_position.z - new_aerofoil->tl_position.z;
					down.w = new_aerofoil->bl_position.w - new_aerofoil->tl_position.w;
					down.x = 0.0f;
					left_height = vector_xyz_magnitude(&down);
					down.x = new_aerofoil->br_position.x - new_aerofoil->tr_position.x;
					down.y = new_aerofoil->br_position.y - new_aerofoil->tr_position.y;
					down.z = new_aerofoil->br_position.z - new_aerofoil->tr_position.z;
					down.w = new_aerofoil->br_position.w - new_aerofoil->tr_position.w;
					down.x = 0.0f;
					right_height = vector_xyz_magnitude(&down);
					width = (float)(fabs(new_aerofoil->tr_position.x - new_aerofoil->tl_position.x)
						+ fabs(new_aerofoil->br_position.x - new_aerofoil->bl_position.x)) * 0.5f;
					depth = (float)(fabs(new_aerofoil->tr_position.y - new_aerofoil->tl_position.y)
						+ fabs(new_aerofoil->br_position.y - new_aerofoil->bl_position.y)) * 0.5f;
					new_aerofoil->area = sqrt(width * width + depth * depth);
					new_aerofoil->area = (left_height + right_height) * 0.5f * new_aerofoil->area;
					new_aerofoil->next = current_body->aerofoil_list;
					current_body->aerofoil_list = new_aerofoil;
					break;
				}
				case FILE_TAG_BUMPER_HEIGHT:
					current_body->bumper_height[1] = get_next_file_float(file_ptr);
					current_body->bumper_height[2] = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_COLLISION_SPHERE:
					new_sphere = &database_sphere[next_free_sphere];
					next_free_sphere++;
					memset(new_sphere, 0, sizeof(COLLISION_SPHERE));
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					new_sphere->position.x = x;
					new_sphere->position.y = y;
					new_sphere->position.z = z;
					new_sphere->position.w = 0.0f;
					new_sphere->radius = get_next_file_float(file_ptr);
					last_sphere = current_body->collision_sphere_list;
					if (last_sphere)
					{
						while (last_sphere->next)
							last_sphere = last_sphere->next;
						last_sphere->next = new_sphere;
					}
					else
					{
						current_body->collision_sphere_list = new_sphere;
					}
					new_sphere->next = NULL;
					break;
				case FILE_TAG_DIMENSIONS:
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					current_body->dimensions.x = x;
					current_body->dimensions.y = y;
					current_body->dimensions.z = z;
					current_body->dimensions.w = 0.0f;
					if (x == 0.0f && y == 0.0f && z == 0.0f)
						calculate_body_dimensions_from_collision_spheres(current_body);
					break;
				case FILE_TAG_GENERIC_BODY_FLAG:
					current_body->generic_body_flag = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_INHERIT_TYPE:
					get_next_file_string(file_ptr, inherit_name, DATABASE_NAME_LENGTH);
					inherit_body = get_database_body_data(inherit_name);
					copy_body_data(current_body, inherit_body);
					current_body->inherit_data = inherit_body;
					break;
				case FILE_TAG_MASS:
					new_mass = &database_point_mass[next_free_point_mass];
					next_free_point_mass++;
					memset(new_mass, 0, sizeof(PHYSICS_POINT_MASS));
					new_mass->type = get_next_file_enum(file_ptr, mass_type_names, NUMBER_OF_MASS_TYPES);
					new_mass->mass = get_next_file_float(file_ptr);
					x = get_next_file_float(file_ptr);
					y = get_next_file_float(file_ptr);
					z = get_next_file_float(file_ptr);
					new_mass->position.x = x;
					new_mass->position.y = y;
					new_mass->position.z = z;
					new_mass->position.w = 0.0f;
					new_mass->next = current_body->point_mass_list;
					current_body->point_mass_list = new_mass;
					current_body->overall_mass += new_mass->mass;
					break;
				case FILE_TAG_MODEL_CD_FACTOR:
					current_body->model_cd_factor = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_MODEL_DOWNFORCE_FACTOR:
					current_body->model_downforce_factor = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_OBJECT_3D_SHAPE:
					get_next_file_string(file_ptr, name, DATABASE_NAME_LENGTH);
					safe_strcpy(current_body->object_3d_shape_name, DATABASE_NAME_LENGTH, name);
					break;
				case FILE_TAG_OPEN_TOP:
					current_body->open_top = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_TYPE:
					new_element = create_linked_list_element(new_body_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_body_database, NULL);
					current_body = (DATABASE_BODY *)(new_element + 1);
					get_next_file_string(file_ptr, current_body->name, DATABASE_NAME_LENGTH);
					current_body->overall_mass = 0.0f;
					current_body->mass_scaling_factor = 1.0f;
					current_body->database_id.database = 0xff;
					current_body->database_id.type = 0xf;
					current_body->database_id.scene = 0xf;
					current_body->database_id.number = 0xffff;
					index++;
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(BODY_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_body_database, 0);
					return;
				default:
#line 452 "\fr3\source\database\db_body.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_BODY: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x51e660
void deinitialise_body_database(void)
{
	destroy_linked_list(new_body_database);
	safe_free(get_game_memory_pool(BODY_MEMORY_POOL), database_point_mass);
	database_point_mass = NULL;
}

// FUNCTION: 0x51e690
void destroy_body_database_element(void *body_data_ptr)
{
	DATABASE_BODY *body_data = body_data_ptr;
	PHYSICS_AEROFOIL *aerofoil;

	aerofoil = body_data->aerofoil_list;
	while (aerofoil)
	{
		body_data->aerofoil_list = body_data->aerofoil_list->next;
		safe_free(get_game_memory_pool(BODY_MEMORY_POOL), aerofoil);
		aerofoil = body_data->aerofoil_list;
	}
}

// FUNCTION: 0x51e6c0
void copy_body_data(DATABASE_BODY *current_body, DATABASE_BODY *inherit_body)
{
	PHYSICS_AEROFOIL *inherit_aerofoil;
	PHYSICS_AEROFOIL *new_aerofoil;

	if (!current_body->aerofoil_list)
	{
		for (inherit_aerofoil = inherit_body->aerofoil_list; inherit_aerofoil; inherit_aerofoil = inherit_aerofoil->next)
		{
			new_aerofoil = safe_malloc_aligned_memory(get_game_memory_pool(BODY_MEMORY_POOL), sizeof(PHYSICS_AEROFOIL), 0);
			memset(new_aerofoil, 0, sizeof(PHYSICS_AEROFOIL));
			new_aerofoil->type = inherit_aerofoil->type;
			new_aerofoil->tl_position.x = inherit_aerofoil->tl_position.x;
			new_aerofoil->tl_position.y = inherit_aerofoil->tl_position.y;
			new_aerofoil->tl_position.z = inherit_aerofoil->tl_position.z;
			new_aerofoil->tl_position.w = inherit_aerofoil->tl_position.w;
			new_aerofoil->original_tl_position.x = inherit_aerofoil->tl_position.x;
			new_aerofoil->original_tl_position.y = inherit_aerofoil->tl_position.y;
			new_aerofoil->original_tl_position.z = inherit_aerofoil->tl_position.z;
			new_aerofoil->original_tl_position.w = inherit_aerofoil->tl_position.w;
			new_aerofoil->tr_position.x = inherit_aerofoil->tr_position.x;
			new_aerofoil->tr_position.y = inherit_aerofoil->tr_position.y;
			new_aerofoil->tr_position.z = inherit_aerofoil->tr_position.z;
			new_aerofoil->tr_position.w = inherit_aerofoil->tr_position.w;
			new_aerofoil->original_tr_position.x = inherit_aerofoil->tr_position.x;
			new_aerofoil->original_tr_position.y = inherit_aerofoil->tr_position.y;
			new_aerofoil->original_tr_position.z = inherit_aerofoil->tr_position.z;
			new_aerofoil->original_tr_position.w = inherit_aerofoil->tr_position.w;
			new_aerofoil->bl_position.x = inherit_aerofoil->bl_position.x;
			new_aerofoil->bl_position.y = inherit_aerofoil->bl_position.y;
			new_aerofoil->bl_position.z = inherit_aerofoil->bl_position.z;
			new_aerofoil->bl_position.w = inherit_aerofoil->bl_position.w;
			new_aerofoil->br_position.x = inherit_aerofoil->br_position.x;
			new_aerofoil->br_position.y = inherit_aerofoil->br_position.y;
			new_aerofoil->br_position.z = inherit_aerofoil->br_position.z;
			new_aerofoil->br_position.w = inherit_aerofoil->br_position.w;
			new_aerofoil->normal.x = inherit_aerofoil->normal.x;
			new_aerofoil->normal.y = inherit_aerofoil->normal.y;
			new_aerofoil->normal.z = inherit_aerofoil->normal.z;
			new_aerofoil->normal.w = inherit_aerofoil->normal.w;
			new_aerofoil->area = inherit_aerofoil->area;
			new_aerofoil->next = current_body->aerofoil_list;
			current_body->aerofoil_list = new_aerofoil;
		}
	}
	current_body->open_top = inherit_body->open_top;
	memcpy(current_body->bumper_height, inherit_body->bumper_height, sizeof(current_body->bumper_height));
	if (current_body->model_cd_factor > 0.0f)
		func_4f8020("Possibly overwriting %s Cd factor when inheriting. Current value %f, new %f", current_body->name,
			current_body->model_cd_factor, inherit_body->model_cd_factor);
	current_body->model_cd_factor = inherit_body->model_cd_factor;
	if (current_body->model_downforce_factor > 0.0f)
		func_4f8020("Possibly overwriting %s Df factor when inheriting. Current value %f, new %f", current_body->name,
			current_body->model_downforce_factor, inherit_body->model_downforce_factor);
	current_body->model_downforce_factor = inherit_body->model_downforce_factor;
	current_body->database_id = inherit_body->database_id;
	current_body->dimensions.x = inherit_body->dimensions.x;
	current_body->dimensions.y = inherit_body->dimensions.y;
	current_body->dimensions.z = inherit_body->dimensions.z;
	current_body->dimensions.w = inherit_body->dimensions.w;
	if (!strlen(current_body->object_3d_shape_name))
		safe_strcpy(current_body->object_3d_shape_name, DATABASE_NAME_LENGTH, inherit_body->object_3d_shape_name);
}

// FUNCTION: 0x51e8e0
DATABASE_BODY *get_database_body_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_body_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_BODY *body_data = (DATABASE_BODY *)(list_element + 1);
		if (!stricmp(body_data->name, name))
			return body_data;
	}
	return NULL;
}

// FUNCTION: 0x51e920
DATABASE_BODY *get_database_body_data_from_database_name(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_body_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_BODY *body_data = (DATABASE_BODY *)(list_element + 1);
		if (!stricmp(body_data->object_3d_shape_name, name))
			return body_data;
	}
	return NULL;
}

// FUNCTION: 0x51e960
DATABASE_BODY *get_database_body_data_from_sub_object_id(OBJECT_3D_ID sub_object_id)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_BODY *body_data;

	for (list_element = new_body_database->first_element; list_element; list_element = list_element->next)
	{
		body_data = (DATABASE_BODY *)(list_element + 1);
		if (body_data->sub_object_id.database == sub_object_id.database
			&& body_data->sub_object_id.type == sub_object_id.type
			&& body_data->sub_object_id.scene == sub_object_id.scene
			&& body_data->sub_object_id.number == sub_object_id.number)
			return body_data;
	}
	return NULL;
}

// FUNCTION: 0x51e9e0
void set_body_database_dimensions(DATABASE_BODY *body_data, int object_number)
{
	float *bounding_box;
	float x;
	float y;
	float z;

	bounding_box = func_43e200(object_number);
	x = bounding_box[1] - bounding_box[0];
	y = bounding_box[3] - bounding_box[2];
	z = bounding_box[5] - bounding_box[4];
	body_data->dimensions.x = x;
	body_data->dimensions.y = y;
	body_data->dimensions.z = z;
	body_data->dimensions.w = 0.0f;
}

// FUNCTION: 0x51ea40
PHYSICS_POINT_MASS *get_database_body_point_mass_list(DATABASE_BODY *body_data)
{
	while (!body_data->point_mass_list)
		body_data = body_data->inherit_data;
	return body_data->point_mass_list;
}

// FUNCTION: 0x51ea60
COLLISION_SPHERE *get_database_body_collision_sphere_list(DATABASE_BODY *body_data)
{
	while (!body_data->collision_sphere_list)
		body_data = body_data->inherit_data;
	return body_data->collision_sphere_list;
}

// FUNCTION: 0x51ea80
void initialise_body_database_sub_object_ids(int database_id)
{
	LINKED_LIST_ELEMENT *list_element;
	float unused;

	for (list_element = new_body_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_BODY *body_data = (DATABASE_BODY *)(list_element + 1);
		body_data->sub_object_id = get_object_3d_sub_object_id_from_name(database_id, body_data->name);
		if (body_data->sub_object_id.database != 0xff && body_data->sub_object_id.type != 0xf
			&& body_data->sub_object_id.scene != 0xf && body_data->sub_object_id.number != 0xffff)
			unused = func_43f150(body_data->sub_object_id);
	}
}

// FUNCTION: 0x51eb00
void walk_body_database(void) /* empty loop, body compiled out */
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_body_database->first_element; list_element; list_element = list_element->next)
		;
}

// FUNCTION: 0x51eb20
DATABASE_BODY *get_closest_database_body(float *bounding_box, float *x_scale, float *y_scale, float *z_scale,
	float *average_scale, OBJECT_3D_ID sub_object_id)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_BODY *closest_body;
	float width;
	float length;
	float height;
	float scale;
	float width_to_length;
	float width_to_height;
	float length_to_height;
	float best_error;
	float best_x_scale;
	float best_y_scale;
	float best_z_scale;
	float unused;
	DATABASE_BODY *body_data;
	float body_width;
	float body_height;
	float body_length;
	float body_width_to_length;
	float body_scale;
	float body_width_to_height;
	float body_length_to_height;
	float ratio1;
	float ratio2;
	float ratio3;
	double error;

	width = bounding_box[1] - bounding_box[0];
	length = bounding_box[5] - bounding_box[4];
	width_to_length = width / length;
	height = bounding_box[3] - bounding_box[2];
	scale = 1.0f / height;
	width_to_height = width * scale;
	length_to_height = length * scale;
	closest_body = NULL;
	best_error = 3.4028235e38f;
	best_x_scale = 0.0f;
	best_y_scale = 0.0f;
	best_z_scale = 0.0f;
	for (list_element = new_body_database->first_element; list_element; list_element = list_element->next)
	{
		body_data = (DATABASE_BODY *)(list_element + 1);
		if (body_data->generic_body_flag)
		{
			body_width = body_data->dimensions.x;
			body_height = body_data->dimensions.y;
			body_length = body_data->dimensions.z;
			body_width_to_length = body_width / body_length;
			body_scale = 1.0f / body_height;
			body_width_to_height = body_width * body_scale;
			body_length_to_height = body_length * body_scale;

			if (width_to_length < body_width_to_length)
				ratio1 = width_to_length / body_width_to_length;
			else
				ratio1 = body_width_to_length / width_to_length;
			if (width_to_height < body_width_to_height)
				ratio2 = width_to_height / body_width_to_height;
			else
				ratio2 = body_width_to_height / width_to_height;
			if (length_to_height < body_length_to_height)
				ratio3 = length_to_height / body_length_to_height;
			else
				ratio3 = body_length_to_height / length_to_height;
			ratio1 = fabs(ratio1 * ratio2 * ratio3);
			error = fabs(1.0f - ratio1);
			if (error < best_error)
			{
				best_x_scale = width / body_width;
				best_y_scale = height / body_height;
				best_z_scale = length / body_length;
				best_error = error;
				closest_body = body_data;
			}
		}
	}
	*x_scale = best_x_scale;
	*y_scale = best_y_scale;
	*z_scale = best_z_scale;
	*average_scale = (*x_scale + *y_scale + *z_scale) * 0.33333334f;
	if (sub_object_id.database == 0xff || sub_object_id.type == 0xf || sub_object_id.scene == 0xf
		|| sub_object_id.number == 0xffff)
		return closest_body;
	unused = func_43f150(sub_object_id);
	return closest_body;
}

// FUNCTION: 0x51ed20
void calculate_body_dimensions_from_collision_spheres(DATABASE_BODY *body_data)
{
	COLLISION_SPHERE *sphere;
	float min_x;
	float max_x;
	float max_y;
	float min_y;
	float min_z;
	float max_z;
	int symmetric;
	float x;
	float y;
	float z;

	min_x = 0.0f;
	max_x = 0.0f;
	min_y = 0.0f;
	max_y = 0.0f;
	min_z = 0.0f;
	max_z = 0.0f;
	symmetric = 1;
	for (sphere = body_data->collision_sphere_list; sphere; sphere = sphere->next)
	{
		float value;

		value = sphere->position.x;
		if (value < 0.0f)
			symmetric = 0;
		value -= sphere->radius;
		if (value < min_x)
			min_x = value;
		value = sphere->position.x + sphere->radius;
		if (value > max_x)
			max_x = value;
		value = sphere->position.y - sphere->radius;
		if (value < min_y)
			min_y = value;
		value = sphere->position.y + sphere->radius;
		if (value > max_y)
			max_y = value;
		value = sphere->position.z - sphere->radius;
		if (value < min_z)
			min_z = value;
		value = sphere->position.z + sphere->radius;
		if (value > max_z)
			max_z = value;
	}
	if (symmetric)
		min_x = -max_x;
	x = max_x - min_x;
	y = max_y - min_y;
	z = max_z - min_z;
	body_data->dimensions.x = x;
	body_data->dimensions.y = y;
	body_data->dimensions.z = z;
	body_data->dimensions.w = 0.0f;
}
