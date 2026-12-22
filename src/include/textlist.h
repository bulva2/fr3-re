/* Lists of textures (\modules5\graphics\textlist.c), for the files that only pass them on. Header name is ours. */
#ifndef TEXTLIST_H
#define TEXTLIST_H

#include <memalloc.h>

typedef struct TEXTURE_LIST TEXTURE_LIST;

extern TEXTURE_LIST *create_texture_list(MEMORY_POOL pool, int maximum_number_of_textures, int maximum_number_of_palettes, int unused);

#endif
