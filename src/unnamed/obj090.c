/* Object 90: intrusive doubly linked lists, used by the network code; original names and file unknown. */

#include <list.h>

// FUNCTION: 0x42f020
void initialise_list(LIST *list)
{
	list->count = 0;
	list->first = 0;
	list->last = 0;
}

// FUNCTION: 0x42f040
void initialise_list_node(LIST_NODE *node, void *data)
{
	node->data = data;
	node->next = 0;
	node->list = 0;
	node->prev = 0;
}

// FUNCTION: 0x42f060
void *get_list_node_data(LIST_NODE *node)
{
	return node->data;
}

// FUNCTION: 0x42f070
int get_list_count(LIST *list)
{
	return list->count;
}

// FUNCTION: 0x42f080
LIST *get_list_node_list(LIST_NODE *node)
{
	return node->list;
}

// FUNCTION: 0x42f090
void insert_list_node(LIST *list, LIST_NODE *node, LIST_NODE *after)
{
	list->count++;
	node->list = list;
	if (after)
	{
		node->prev = after;
		node->next = after->next;
		if (after->next)
			after->next->prev = node;
		else
			list->last = node;
		after->next = node;
	}
	else
	{
		node->prev = 0;
		node->next = list->first;
		if (list->first)
			list->first->prev = node;
		else
			list->last = node;
		list->first = node;
	}
}

// FUNCTION: 0x42f0d0
void remove_list_node(LIST *list, LIST_NODE *node)
{
	list->count--;
	if (node->prev)
		node->prev->next = node->next;
	else
		list->first = node->next;
	if (node->next)
		node->next->prev = node->prev;
	else
		list->last = node->prev;
	node->prev = 0;
	node->next = 0;
	node->list = 0;
}

// FUNCTION: 0x42f120
LIST_NODE *get_list_first_node(LIST *list)
{
	return list->first;
}

// FUNCTION: 0x42f130
LIST_NODE *get_list_next_node(LIST_NODE *node)
{
	return node->next;
}

// FUNCTION: 0x42f140
LIST_NODE *get_list_previous_node(LIST_NODE *node)
{
	return node->prev;
}

// FUNCTION: 0x42f150
LIST_NODE *get_list_last_node(LIST *list)
{
	return list->last;
}
