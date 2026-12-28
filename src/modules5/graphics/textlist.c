/* \modules5\graphics\textlist.c (FR2's path): lists of the textures, and their palettes, that a scene needs loaded. Names are FR2's
   except the two func_ ones, which FR2 doesn't have. Original range 0x40ed20-0x40f0a2. */

#include <safemem.h>

/* known members only */
typedef struct
{
	int unknown_0[4];
	void *palette;
} TEXTURE;

typedef struct
{
	int unknown_0;
	int number_of_textures;
	int number_of_palettes;
	int maximum_number_of_textures;
	int maximum_number_of_palettes;
	TEXTURE **textures;
	void **palettes;
} TEXTURE_LIST;

void merge_texture_lists(TEXTURE_LIST *destination, TEXTURE_LIST *source);

// FUNCTION: 0x40ed20
TEXTURE_LIST *create_texture_list(MEMORY_POOL pool, int maximum_number_of_textures, int maximum_number_of_palettes, int unused)
{
	TEXTURE_LIST *list = safe_malloc_aligned_memory(pool, sizeof(TEXTURE_LIST), 0);

	list->unknown_0 = 0;
	list->number_of_textures = 0;
	list->number_of_palettes = 0;
	list->maximum_number_of_textures = maximum_number_of_textures;
	list->maximum_number_of_palettes = maximum_number_of_palettes;
	if (list->maximum_number_of_textures > 0)
		list->textures = safe_malloc_aligned_memory(pool, list->maximum_number_of_textures * sizeof(TEXTURE *), 0);
	else
		list->textures = 0;
	if (list->maximum_number_of_palettes > 0)
		list->palettes = safe_malloc_aligned_memory(pool, list->maximum_number_of_palettes * sizeof(void *), 0);
	else
		list->palettes = 0;
	return list;
}

// FUNCTION: 0x40edc0
void reset_texture_list(TEXTURE_LIST *list)
{
	list->unknown_0 = 0;
	list->number_of_textures = 0;
	list->number_of_palettes = 0;
}

// FUNCTION: 0x40ede0
void add_texture_to_texture_list(TEXTURE_LIST *destination, TEXTURE *texture)
{
	TEXTURE_LIST list;

	list.number_of_textures = 1;
	list.textures = &texture;
	merge_texture_lists(destination, &list);
}

// FUNCTION: 0x40ee10
int get_texture_in_texture_list(TEXTURE_LIST *list, TEXTURE *texture)
{
	int list_index;

	for (list_index = 0; list_index < list->number_of_textures; list_index++)
		if (list->textures[list_index] == texture)
			return 1;
	return 0;
}

// FUNCTION: 0x40ee50
void merge_texture_lists(TEXTURE_LIST *destination, TEXTURE_LIST *source)
{
	int source_index;
	int destination_index;
	int palette_index;
	int found;

	for (source_index = 0; source_index < source->number_of_textures; source_index++)
	{
		found = 0;
		for (destination_index = 0; destination_index < destination->number_of_textures; destination_index++)
		{
			if (source->textures[source_index] == destination->textures[destination_index])
			{
				found = 1;
				break;
			}
		}
		if (!found)
		{
			destination->textures[destination->number_of_textures] = source->textures[source_index];
			destination->number_of_textures++;
			if (source->textures[source_index]->palette)
			{
				found = 0;
				for (palette_index = 0; palette_index < destination->number_of_palettes; palette_index++)
				{
					if (destination->palettes[palette_index] == source->textures[source_index]->palette)
					{
						found = 1;
						break;
					}
				}
				if (!found)
				{
					TEXTURE *texture = source->textures[source_index];
					void **palettes = destination->palettes;
					int index = destination->number_of_palettes;

					palettes[index] = texture->palette;
					destination->number_of_palettes++;
				}
			}
		}
	}
}

/* Moves the textures that are in both `source` and `list` from `source` to `destination`. */
// FUNCTION: 0x40ef50
void move_shared_textures_to_texture_list(TEXTURE_LIST *destination, TEXTURE_LIST *source, TEXTURE_LIST *list)
{
	int list_index;
	int destination_index;
	int found;
	int count;
	int source_index;

	for (source_index = 0; source_index < source->number_of_textures; source_index++)
	{
		TEXTURE *texture = source->textures[source_index];

		for (list_index = 0; list_index < list->number_of_textures; list_index++)
		{
			TEXTURE *other = list->textures[list_index];

			if (other == texture)
			{
				source->textures[source_index] = 0;
				found = 0;
				for (destination_index = 0; destination_index < destination->number_of_textures; destination_index++)
				{
					if (destination->textures[destination_index] == texture)
					{
						found = 1;
						break;
					}
				}
				if (!found)
				{
					destination->textures[destination->number_of_textures] = texture;
					destination->number_of_textures++;
				}
			}
		}
	}
	count = 0;
	for (source_index = 0; source_index < source->number_of_textures; source_index++)
	{
		if (source->textures[source_index])
		{
			source->textures[count] = source->textures[source_index];
			count++;
		}
	}
	source->number_of_textures = count;
}

/* A list over arrays the caller has. */
// FUNCTION: 0x40f080
void initialise_texture_list_from_arrays(TEXTURE_LIST *list, TEXTURE **textures, int number_of_textures, void **palettes, int number_of_palettes)
{
	list->unknown_0 = 0;
	list->textures = textures;
	list->palettes = palettes;
	list->number_of_textures = number_of_textures;
	list->maximum_number_of_textures = number_of_textures;
	list->number_of_palettes = number_of_palettes;
	list->maximum_number_of_palettes = number_of_palettes;
}
