/* \modules5\misc\linklist.c: the linked list system itself, and finding elements. The lists are in linklist.h. Header name is ours. */
#ifndef LISTSYS_H
#define LISTSYS_H

#include <linklist.h>

extern void initialise_linked_list_system(void);
extern void deinitialise_linked_list_system(void);
extern void set_linked_list_allowed_to_traverse_flag(LINKED_LIST *linked_list, int flag);
extern LINKED_LIST_ELEMENT *get_linked_list_element_from_data(LINKED_LIST *linked_list, void *data_ptr);
extern LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list);
extern void set_linked_list_system_allowed_to_traverse_flag(int flag);

#endif
