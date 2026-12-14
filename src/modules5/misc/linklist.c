/* \modules5\misc\linklist.c - doubly linked lists of fixed-size elements, optionally from a premalloced block.
   Original range 0x42ebb0-0x42f016. Names from FR2's modules4 linklist.c stabs; FR3 adds premalloced elements
   (create_linked_list's fifth parameter) and a few functions whose names are ours (marked). */

#include <string.h>
#include <linklist.h>
#include <debug.h>

typedef int MEMORY_POOL;

extern MEMORY_POOL create_memory_pool(const char *name);
extern void *safe_malloc_aligned_memory(MEMORY_POOL pool, int size, int align);
extern void safe_free(MEMORY_POOL pool, void *ptr);
#define ERROR1(fmt, a) { set_error_location(__FILE__, __LINE__, 0); error_printf(fmt, a); }

static LINKED_LIST *system_linked_lists = NULL;
static int allowed_to_traverse_linked_lists_flag = 1;
static MEMORY_POOL linked_list_memory_pool;

// FUNCTION: 0x42ebb0
void initialise_linked_list_system(void)
{
	linked_list_memory_pool = create_memory_pool("Linked List system");
}

// FUNCTION: 0x42ebc0
void deinitialise_linked_list_system(void)
{
	LINKED_LIST *linked_list;

	linked_list = system_linked_lists;
	while (linked_list)
	{
		LINKED_LIST *destroy_list = linked_list;
		linked_list = linked_list->next;
		destroy_linked_list(destroy_list);
	}
}

// FUNCTION: 0x42ebe0
LINKED_LIST *create_linked_list(const char *name, int element_size, ELEMENT_DESTROY_FUNCTION element_destroy_function,
	int allowed_to_traverse, int number_of_premalloced_elements, int unused1, int unused2) /* two unused stack parameters: ret 0xc */
{
	LINKED_LIST *new_list;
	int element_block_size;

	new_list = safe_malloc_aligned_memory(linked_list_memory_pool, sizeof(LINKED_LIST), 0);
	memset(new_list, 0, sizeof(LINKED_LIST));
	if ((new_list->number_of_premalloced_elements = number_of_premalloced_elements) > 0)
	{
		element_block_size = (element_size + sizeof(LINKED_LIST_ELEMENT)) * new_list->number_of_premalloced_elements;
		new_list->premalloced_elements = safe_malloc_aligned_memory(linked_list_memory_pool, element_block_size, 0);
		memset(new_list->premalloced_elements, 0, element_block_size);
	}
	new_list->allowed_to_edit = 1;
	new_list->element_size = element_size;
	new_list->element_destroy_function = element_destroy_function;
	new_list->allowed_to_traverse = allowed_to_traverse;
	if (system_linked_lists)
		system_linked_lists->prev = new_list;
	new_list->prev = NULL;
	new_list->next = system_linked_lists;
	system_linked_lists = new_list;
	return new_list;
}

// FUNCTION: 0x42ec90
void destroy_linked_list(LINKED_LIST *linked_list)
{
	LINKED_LIST *prev_linked_list;
	LINKED_LIST *next_linked_list;
	LINKED_LIST_ELEMENT *list_element;
	int loop;

	set_linked_list_allowed_to_edit_flag(linked_list, 1);
	for (list_element = linked_list->first_element; list_element; list_element = linked_list->first_element)
		destroy_linked_list_element(list_element);
	if (linked_list->number_of_premalloced_elements > 0)
	{
		int element_size = linked_list->element_size + sizeof(LINKED_LIST_ELEMENT);
		for (loop = 0; loop < linked_list->number_of_premalloced_elements; loop++)
		{
			if (linked_list->premalloced_elements[loop * element_size])
			{
#line 440 "\modules5\misc\linklist.c"
				ERROR1("Premalloced element %d still in use in list", loop);
			}
		}
		linked_list->number_of_premalloced_elements = 0;
		safe_free(linked_list_memory_pool, linked_list->premalloced_elements);
		linked_list->premalloced_elements = NULL;
		linked_list->first_element = NULL;
	}
	prev_linked_list = linked_list->prev;
	next_linked_list = linked_list->next;
	if (prev_linked_list)
		prev_linked_list->next = next_linked_list;
	if (next_linked_list)
		next_linked_list->prev = prev_linked_list;
	if (linked_list == system_linked_lists)
		system_linked_lists = next_linked_list;
	safe_free(linked_list_memory_pool, linked_list);
}

// FUNCTION: 0x42ed60
LINKED_LIST_ELEMENT *create_linked_list_element(LINKED_LIST *linked_list, int element_id, int unused1, int unused2) /* EBX, ECX not saved */
{
	LINKED_LIST_ELEMENT *new_element;
	int element_size;
	int loop;

	new_element = NULL;
	element_size = linked_list->element_size + sizeof(LINKED_LIST_ELEMENT);
	if (linked_list->number_of_premalloced_elements > 0)
	{
		for (loop = 0; loop < linked_list->number_of_premalloced_elements; loop++)
		{
			LINKED_LIST_ELEMENT *list_element = (LINKED_LIST_ELEMENT *)(linked_list->premalloced_elements + loop * element_size);
			if (!list_element->in_use)
			{
				memset(list_element, 0, element_size);
				new_element = list_element;
				list_element->in_use = 1;
				break;
			}
		}
	}
	else
	{
		new_element = safe_malloc_aligned_memory(linked_list_memory_pool, element_size, 0);
		memset(new_element, 0, element_size);
	}
	new_element->element_id = element_id;
	return new_element;
}

// FUNCTION: 0x42ee00
void destroy_linked_list_element(LINKED_LIST_ELEMENT *list_element)
{
	LINKED_LIST *linked_list;

	linked_list = list_element->linked_list;
	if (linked_list && linked_list->element_destroy_function)
		linked_list->element_destroy_function(list_element + 1);
	remove_linked_list_element_from_linked_list(list_element);
	if (linked_list && linked_list->number_of_premalloced_elements == 0)
		safe_free(linked_list_memory_pool, list_element);
	else
		list_element->in_use = 0;
}

// FUNCTION: 0x42ee40
void destroy_all_linked_list_elements(LINKED_LIST *linked_list) /* ours */
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = linked_list->first_element; list_element; list_element = linked_list->first_element)
		destroy_linked_list_element(list_element);
}

// FUNCTION: 0x42ee60
void insert_linked_list_element_into_linked_list(LINKED_LIST_ELEMENT *list_element, LINKED_LIST *linked_list,
	LINKED_LIST_ELEMENT *prev_element)
{
	LINKED_LIST_ELEMENT *prev_next_element;
	LINKED_LIST_ELEMENT *next_element;

	list_element->linked_list = linked_list;
	if (!prev_element)
	{
		next_element = linked_list->first_element;
		if (next_element)
			next_element->prev = list_element;
		list_element->next = next_element;
		linked_list->first_element = list_element;
	}
	else
	{
		prev_next_element = prev_element->next;
		prev_element->next = list_element;
		list_element->prev = prev_element;
		if (prev_next_element)
		{
			prev_next_element->prev = list_element;
			list_element->next = prev_next_element;
		}
	}
	linked_list->number_of_elements++;
}

// FUNCTION: 0x42eea0
void remove_linked_list_element_from_linked_list(LINKED_LIST_ELEMENT *list_element)
{
	LINKED_LIST *linked_list;

	linked_list = list_element->linked_list;
	if (linked_list)
	{
		LINKED_LIST_ELEMENT *prev_element = list_element->prev;
		LINKED_LIST_ELEMENT *next_element = list_element->next;
		if (prev_element)
			prev_element->next = next_element;
		if (next_element)
			next_element->prev = prev_element;
		if (list_element == linked_list->first_element)
			linked_list->first_element = next_element;
		list_element->next = NULL;
		list_element->prev = NULL;
		list_element->linked_list = NULL;
		linked_list->number_of_elements--;
	}
}

// FUNCTION: 0x42eef0
LINKED_LIST *get_first_system_linked_list(void) /* ours */
{
	return system_linked_lists;
}

// FUNCTION: 0x42ef00
LINKED_LIST *get_prev_linked_list(LINKED_LIST *linked_list) /* ours */
{
	return linked_list->prev;
}

// FUNCTION: 0x42ef10
LINKED_LIST *get_next_linked_list(LINKED_LIST *linked_list) /* ours */
{
	return linked_list->next;
}

// FUNCTION: 0x42ef20
int get_linked_list_number_of_elements(LINKED_LIST *linked_list)
{
	return linked_list->number_of_elements;
}

// FUNCTION: 0x42ef30
void set_linked_list_allowed_to_traverse_flag(LINKED_LIST *linked_list, int flag)
{
	linked_list->allowed_to_traverse = flag;
}

// FUNCTION: 0x42ef40
int get_linked_list_allowed_to_traverse_flag(LINKED_LIST *linked_list)
{
	return (unsigned char)linked_list->allowed_to_traverse;
}

// FUNCTION: 0x42ef50
void set_linked_list_allowed_to_edit_flag(LINKED_LIST *linked_list, int flag)
{
	linked_list->allowed_to_edit = flag;
}

// FUNCTION: 0x42ef60
int get_linked_list_element_size(LINKED_LIST *linked_list)
{
	return linked_list->element_size;
}

// FUNCTION: 0x42ef70
LINKED_LIST_ELEMENT *get_linked_list_element_from_id(LINKED_LIST *linked_list, int element_id)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = linked_list->first_element; list_element; list_element = list_element->next)
	{
		if (element_id == list_element->element_id)
			return list_element;
	}
	return NULL;
}

// FUNCTION: 0x42ef90
LINKED_LIST_ELEMENT *get_safe_linked_list_element_from_id(LINKED_LIST *linked_list, int element_id)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = linked_list->first_element; list_element; list_element = list_element->next)
	{
		if (element_id == list_element->element_id)
			return list_element;
	}
	return NULL;
}

// FUNCTION: 0x42efb0
LINKED_LIST_ELEMENT *get_linked_list_element_from_data(LINKED_LIST *linked_list, void *data_ptr)
{
	LINKED_LIST_ELEMENT *list_element;

	for (list_element = linked_list->first_element; list_element; list_element = list_element->next)
	{
		if ((void *)(list_element + 1) == data_ptr)
			return list_element;
	}
	return NULL;
}

// FUNCTION: 0x42efd0
LINKED_LIST_ELEMENT *get_linked_list_last_element(LINKED_LIST *linked_list)
{
	LINKED_LIST_ELEMENT *list_element;
	LINKED_LIST_ELEMENT *last_element;

	list_element = linked_list->first_element;
	last_element = NULL;
	while (list_element)
	{
		last_element = list_element;
		list_element = list_element->next;
	}
	return last_element;
}

// FUNCTION: 0x42eff0
int get_linked_list_allowed_to_edit_flag(LINKED_LIST *linked_list)
{
	return (unsigned char)linked_list->allowed_to_edit;
}

// FUNCTION: 0x42f000
int get_linked_list_system_allowed_to_traverse_flag(void)
{
	return allowed_to_traverse_linked_lists_flag;
}

// FUNCTION: 0x42f010
void set_linked_list_system_allowed_to_traverse_flag(int flag)
{
	allowed_to_traverse_linked_lists_flag = flag;
}
