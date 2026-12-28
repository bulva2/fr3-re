/* \modules5\graphics\pc\texgraph.c: creating a texture graphic from its file. Header name is ours. */
#ifndef TEXCREAT_H
#define TEXCREAT_H

#include <texgraph.h>

extern TEXTURE_GRAPHIC *create_texture_graphic(MEMORY_POOL pool, char *filename, unsigned int usage_flags, int load_type);

#endif
