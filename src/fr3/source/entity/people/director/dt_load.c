/* \fr3\source\entity\people\director\dt_load.c: a director's cameras and viewports, read from the camera files. Names
   are ours. */

#include <debug.h>
#include <gamepool.h>
#include <file_tag.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>

extern char *director_viewport_config_type_names[];
extern char *director_viewport_aspect_ratio_type_names[];
extern ENTITY *load_camera(TAG_MEMORY_FILE *file_ptr, ENTITY *director);
extern DIRECTOR_VIEWPORT (*create_director_viewports(ENTITY *director, int config))[2][2];

void load_director_viewport_config(ENTITY *director, TAG_MEMORY_FILE *file_ptr, int config);

// FUNCTION: 0x4e4810
void load_director_cameras(ENTITY *director, char *filename)
{
	TAG_MEMORY_FILE *file_ptr = load_tag_memory_file(get_game_memory_pool(0x22), filename, 0, application_file_tags, 0x16b);
	int tag = get_next_file_tag(file_ptr, 2);

	while (1)
	{
		switch (tag)
		{
			case FILE_TAG_END:
				close_tag_memory_file(get_game_memory_pool(0x22), file_ptr);
				return;
			case FILE_TAG_CAMERA_SYSTEM_CAMERA:
				load_camera(file_ptr, director);
				tag = get_next_file_tag(file_ptr, 2);
				break;
			default:
#line 85 "\fr3\source\entity\people\director\dt_load.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("DIRECTOR: Invalid file tag found in camera data file");
				break;
		}
	}
}

// FUNCTION: 0x4e48a0
void load_director_viewports(ENTITY *director, char *filename)
{
	TAG_MEMORY_FILE *file_ptr = load_tag_memory_file(get_game_memory_pool(0x22), filename, 0, application_file_tags, 0x16b);
	int done = 0;
	int tag = get_next_file_tag(file_ptr, 2);

	while (!done)
	{
		switch (tag)
		{
			case FILE_TAG_END:
				done = 1;
				break;
			case FILE_TAG_CAMERA_SYSTEM_DIRECTOR_VIEWPORT:
				load_director_viewport_config(director, file_ptr,
					get_next_file_enum(file_ptr, director_viewport_config_type_names, 3));
				break;
			default:
#line 156 "\fr3\source\entity\people\director\dt_load.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("DIRECTOR: Invalid File Tag - Loading Viewports From %s", filename);
				break;
		}

		tag = skip_to_next_file_tag(file_ptr, FILE_TAG_CAMERA_SYSTEM_DIRECTOR_VIEWPORT, 2);
	}
	close_tag_memory_file(get_game_memory_pool(0x22), file_ptr);
}

// FUNCTION: 0x4e4960
void load_director_viewport_config(ENTITY *director, TAG_MEMORY_FILE *file_ptr, int config)
{
	DIRECTOR_VIEWPORT (*viewports)[2][2] = create_director_viewports(director, config);
	int aspect_ratio;

	for (aspect_ratio = 1; aspect_ratio < 3; aspect_ratio++)
	{
		int number;

		get_next_file_enum(file_ptr, director_viewport_aspect_ratio_type_names, 3);
		for (number = 0; number < 2; number++)
		{
			int player;

			for (player = 0; player <= number; player++)
			{
				DIRECTOR_VIEWPORT viewport;

				viewport.x1 = get_next_file_float(file_ptr);
				viewport.y1 = get_next_file_float(file_ptr);
				viewport.x2 = get_next_file_float(file_ptr);
				viewport.y2 = get_next_file_float(file_ptr);
				set_director_viewport_size(&viewport, aspect_ratio);
				viewports[aspect_ratio][number][player] = viewport;
			}
		}
	}
}
