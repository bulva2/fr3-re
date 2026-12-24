/* \fr3\source\database\db_mat.c - material database, read from cars\matdata.
   Original range 0x521b20-0x521e46. Not in FR2: names ours, in the style of db_gearb.c. */

#include "database.h"

#define MATERIAL_MEMORY_POOL 16

/* FR3's object ids are packed bitfields (FR2 used a plain int); field names ours */
typedef struct
{
	unsigned int database : 8;
	unsigned int type : 4;
	unsigned int scene : 4;
	unsigned int number : 16;
} OBJECT_3D_ID;

typedef struct
{
	unsigned char b;
	unsigned char g;
	unsigned char r;
	unsigned char a;
} RGB_COLOUR;

typedef struct DATABASE_MATERIAL_STRUCT
{
	char name[DATABASE_NAME_LENGTH];
	char sparkable;
	char moveable;
	float mass_scaling_factor;
	OBJECT_3D_ID sub_object_id;
	OBJECT_3D_ID resettable_sub_object_id;
	RGB_COLOUR colour;
} DATABASE_MATERIAL_STRUCT;

typedef DATABASE_MATERIAL_STRUCT DATABASE_MATERIAL;

extern OBJECT_3D_ID get_object_3d_scene_link_type_id_from_name(int database_id, char *name);

void destroy_material_database_element(void *material_data_ptr);

LINKED_LIST *new_material_database = NULL;

// FUNCTION: 0x521b20
void initialise_material_database(void)
{
	TAG_MEMORY_FILE *file_ptr;
	DATABASE_MATERIAL *current_material;
	int index;

	new_material_database = create_linked_list("Material Database", sizeof(DATABASE_MATERIAL), destroy_material_database_element,
		0, 0, 0, 0);
	index = 0;
	current_material = NULL;
	file_ptr = load_game_tag_memory_file(MATERIAL_MEMORY_POOL, "cars\\matdata", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);
	if (file_ptr->file)
	{
		while (1)
		{
			int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
			switch (tag)
			{
				int red;
				int green;
				int blue;
				LINKED_LIST_ELEMENT *new_element;

				case FILE_TAG_TYPE:
					new_element = create_linked_list_element(new_material_database, index, 0, 0);
					insert_linked_list_element_into_linked_list(new_element, new_material_database, NULL);
					current_material = (DATABASE_MATERIAL *)(new_element + 1);
					get_next_file_word(file_ptr, current_material->name, DATABASE_NAME_LENGTH);
					current_material->mass_scaling_factor = 1.0f;
					index++;
					break;
				case FILE_TAG_END:
					close_game_tag_memory_file(MATERIAL_MEMORY_POOL, file_ptr);
					set_linked_list_allowed_to_edit_flag(new_material_database, 0);
					return;
				case FILE_TAG_COLOUR:
					red = get_next_file_int(file_ptr);
					green = get_next_file_int(file_ptr);
					blue = get_next_file_int(file_ptr);
					current_material->colour.a = 255;
					current_material->colour.r = red;
					current_material->colour.g = green;
					current_material->colour.b = blue;
					break;
				case FILE_TAG_MASS_SCALING_FACTOR:
					current_material->mass_scaling_factor = get_next_file_float(file_ptr);
					break;
				case FILE_TAG_MOVEABLE:
					current_material->moveable = get_next_file_int(file_ptr);
					break;
				case FILE_TAG_SPARKABLE:
					current_material->sparkable = get_next_file_int(file_ptr);
					break;
				default:
#line 148 "\fr3\source\database\db_mat.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("DB_MATERIAL: unknown data file tag %d", tag);
					break;
			}
		}
	}
}

// FUNCTION: 0x521ca0
void deinitialise_material_database(void)
{
	destroy_linked_list(new_material_database);
}

// FUNCTION: 0x521cb0
void initialise_material_database_sub_object_ids(int database_id)
{
	LINKED_LIST_ELEMENT *list_element;
	char resettable_name[64];

	for (list_element = new_material_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_MATERIAL *material_data = (DATABASE_MATERIAL *)(list_element + 1);
		material_data->sub_object_id = get_object_3d_scene_link_type_id_from_name(database_id, material_data->name);
		safe_sprintf(resettable_name, 64, "%s_RESETTABLE", material_data->name);
		material_data->resettable_sub_object_id = get_object_3d_scene_link_type_id_from_name(database_id, resettable_name);
	}
}

// FUNCTION: 0x521d10
void walk_material_database(void) /* empty loop, body compiled out */
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_material_database->first_element; list_element; list_element = list_element->next)
		;
}

// FUNCTION: 0x521d30
void destroy_material_database_element(void *material_data_ptr)
{
}

// FUNCTION: 0x521d40
LINKED_LIST *get_material_database(void)
{
	return new_material_database;
}

// FUNCTION: 0x521d50
DATABASE_MATERIAL *get_database_material_data(char *name)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = new_material_database->first_element; list_element; list_element = list_element->next)
	{
		DATABASE_MATERIAL *material_data = (DATABASE_MATERIAL *)(list_element + 1);
		if (!stricmp(material_data->name, name))
			return material_data;
	}
	return NULL;
}

// FUNCTION: 0x521d90
DATABASE_MATERIAL *get_database_material_data_from_sub_object_id(OBJECT_3D_ID sub_object_id)
{
	LINKED_LIST_ELEMENT *list_element;
	DATABASE_MATERIAL *material_data;

	for (list_element = new_material_database->first_element; list_element; list_element = list_element->next)
	{
		material_data = (DATABASE_MATERIAL *)(list_element + 1);
		if (material_data->sub_object_id.database == sub_object_id.database
			&& material_data->sub_object_id.type == sub_object_id.type
			&& material_data->sub_object_id.scene == sub_object_id.scene
			&& material_data->sub_object_id.number == sub_object_id.number)
			return material_data;
		if (material_data->resettable_sub_object_id.database == sub_object_id.database
			&& material_data->resettable_sub_object_id.type == sub_object_id.type
			&& material_data->resettable_sub_object_id.scene == sub_object_id.scene
			&& material_data->resettable_sub_object_id.number == sub_object_id.number)
			return material_data;
	}
	return NULL;
}
