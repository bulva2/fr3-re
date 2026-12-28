/* \fr3\source\misc\savelist.c: the list of data blocks that go into a save, each under an id made from its name. Header name is ours. */
#ifndef SAVELIST_H
#define SAVELIST_H

#include <pack.h>

extern void add_to_save_list(void *data, char *name, int size, int instance);
extern int pack_save_list(PACK_DATA *pack_data, int pack);
extern int unpack_save_list(PACK_DATA *pack_data);
extern int get_save_list_checksum(void);

#endif
