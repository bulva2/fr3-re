/* Object 90 (src/unnamed/obj090.c): intrusive doubly linked lists; the nodes are members of the listed structures.
   Header and type names are ours. */
#ifndef LIST_H
#define LIST_H

typedef struct LIST_STRUCT LIST;

typedef struct LIST_NODE_STRUCT
{
	struct LIST_NODE_STRUCT *next;
	struct LIST_NODE_STRUCT *prev;
	LIST *list;
	void *data;
} LIST_NODE;

struct LIST_STRUCT
{
	int count;
	LIST_NODE *first;
	LIST_NODE *last;
};

extern void initialise_list(LIST *list);
extern void initialise_list_node(LIST_NODE *node, void *data);
extern void *get_list_node_data(LIST_NODE *node);
extern int get_list_count(LIST *list);
extern LIST *get_list_node_list(LIST_NODE *node);
extern void insert_list_node(LIST *list, LIST_NODE *node, LIST_NODE *after);
extern void remove_list_node(LIST *list, LIST_NODE *node);
extern LIST_NODE *get_list_first_node(LIST *list);
extern LIST_NODE *get_list_next_node(LIST_NODE *node);
extern LIST_NODE *get_list_previous_node(LIST_NODE *node);
extern LIST_NODE *get_list_last_node(LIST *list);

#endif
