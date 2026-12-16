/* \fr3\source\entity\general\world\wo_init.c: the world entity's points tables, read from the file "world". Names from FR2,
   except read_world_entity_data. */

#include <string.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <file_tag.h>

extern char *application_file_tags[];
extern char *difficulty_level_names[];
extern char *driver_rating_names[];

void read_world_entity_data(ENTITY *en);

// FUNCTION: 0x4d2370
void initialise_world_entity(ENTITY *en)
{
	set_entity_list_no_parent_on_insert_flag(0);
	memset((char *)en->data + 0x20, 0, 0x2c);
	read_world_entity_data(en);
	set_entity_list_no_parent_on_insert_flag(1);
}

// FUNCTION: 0x4d23b0
void read_world_entity_data(ENTITY *en)
{
	TAG_MEMORY_FILE *file_ptr = load_game_tag_memory_file(0x32, "world", 0, application_file_tags,
		NUMBER_OF_APPLICATION_FILE_TAGS);

	while (1)
	{
		int tag = get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
		int loop;
		int index;

		switch (tag)
		{
			case FILE_TAG_DRIVER_RATING_DIFFICULTY_LEVEL_POINTS:
				for (loop = 1; loop < 4; loop++)
				{
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					index = get_next_file_enum(file_ptr, difficulty_level_names, 4);
					((WORLD_ENTITY *)en->data)->difficulty_level_points[index] = get_next_file_int(file_ptr);
				}
				break;
			case FILE_TAG_DRIVER_RATING_SCORES:
				for (loop = 1; loop < 7; loop++)
				{
					get_next_file_tag(file_ptr, FILE_TAG_APPLICATION_DATABASE);
					index = get_next_file_enum(file_ptr, driver_rating_names, 7);
					((WORLD_ENTITY *)en->data)->driver_rating_score[index] = get_next_file_int(file_ptr);
				}
				break;
			case FILE_TAG_END:
				close_game_tag_memory_file(0x32, file_ptr);
				return;
			default:
#line 151 "\fr3\source\entity\general\world\wo_init.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unknown tag %d", tag);
				break;
		}
	}
}
