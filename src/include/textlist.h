/* Lists of textures (\modules5\graphics\textlist.c), for the files that only pass them on. Header name is ours. */
#ifndef TEXTLIST_H
#define TEXTLIST_H

#include <memalloc.h>

typedef struct TEXTURE_LIST
{
	int unknown_0;
	int number_of_textures;
	int number_of_palettes;
	int maximum_number_of_textures;
	int maximum_number_of_palettes;
	struct TEXTURE_STRUCT **textures;
	void **palettes;
} TEXTURE_LIST;

extern TEXTURE_LIST *create_texture_list(MEMORY_POOL pool, int maximum_number_of_textures, int maximum_number_of_palettes, int unused);
extern void reset_texture_list(TEXTURE_LIST *list);
extern void add_texture_to_texture_list(TEXTURE_LIST *destination, struct TEXTURE_STRUCT *texture);
extern int get_texture_in_texture_list(TEXTURE_LIST *list, struct TEXTURE_STRUCT *texture);
extern void merge_texture_lists(TEXTURE_LIST *destination, TEXTURE_LIST *source);

#endif
