/* \modules5\input\ev_stack.c: the stack of event functions (one per screen or overlay) that receive the input events. */

#include <string.h>
#include <safemem.h>
#include <safestr.h>
#include <debug.h>

#define UNNAMED_EVENT "Unnamed"

typedef struct EVENT_STACK_STRUCT
{
	void (*function)(void);
	char *name;
	unsigned int event_id : 10;
	unsigned int overlay : 1;
	unsigned int stop : 1;
	struct EVENT_STACK_STRUCT *prev;
	struct EVENT_STACK_STRUCT *next;
} EVENT_STACK;

extern void clear_input_events(void);

void push_event_lowlevel(void (*function)(void), char *name, int overlay);
void display_event_stack(void);

int event_stack_initialised = 0;
int event_stack_debug_output = 0;

EVENT_STACK *event_stack_head;
int event_stack_id;
EVENT_STACK *event_stack_tail;
MEMORY_POOL event_stack_pool;

// FUNCTION: 0x4778e0
void initialise_event_stack(void)
{
	if (event_stack_initialised)
		return;
	event_stack_initialised = 1;
	event_stack_debug_output = 0;
	event_stack_id = 0;
	event_stack_head = 0;
	event_stack_tail = 0;
	event_stack_pool = create_memory_pool("Event Stack");
}

// FUNCTION: 0x477930
void deinitialise_event_stack(void)
{
	EVENT_STACK *this_event;

	event_stack_initialised = 0;
	this_event = event_stack_head;
	while (this_event)
	{
		this_event = event_stack_head->next;
		safe_free(event_stack_pool, event_stack_head);
		event_stack_head = this_event;
	}
}

// FUNCTION: 0x477970
EVENT_STACK *get_event_stack_head(void)
{
	return event_stack_head;
}

// FUNCTION: 0x477980
void set_event_stack_debug_output(void)
{
	event_stack_debug_output = 0;
}

// FUNCTION: 0x477990
void push_event_lowlevel(void (*function)(void), char *name, int overlay)
{
	EVENT_STACK *event = safe_malloc_aligned_memory(event_stack_pool, sizeof(EVENT_STACK), 0);
	int size;

	event->overlay = overlay;
	event->name = 0;
	event->function = function;
	event->stop = 0;
	event->event_id = event_stack_id++;
	if (name)
	{
		size = strlen(name) + 1;
		event->name = safe_malloc_aligned_memory(event_stack_pool, size, 0);
		safe_sprintf(event->name, size, "%s", name);
	}
	else
	{
		size = strlen(UNNAMED_EVENT) + 1;
		event->name = safe_malloc_aligned_memory(event_stack_pool, size, 0);
		safe_sprintf(event->name, size, UNNAMED_EVENT);
	}
	if (!overlay)
		clear_input_events();
	function();
	if (!event_stack_head)
	{
		event->next = 0;
		event->prev = 0;
		event_stack_head = event;
		event_stack_tail = event;
	}
	else
	{
		event->prev = event_stack_head;
		event_stack_head->next = event;
		event_stack_head = event;
		event->next = 0;
	}
	display_event_stack();
}

// FUNCTION: 0x477ad0
void push_events(void (*function)(void), char *name)
{
	push_event_lowlevel(function, name, 0);
}

// FUNCTION: 0x477ae0
void push_overlay_events(void (*function)(void), char *name)
{
	push_event_lowlevel(function, name, 1);
}

// FUNCTION: 0x477af0
void push_stop_events(void)
{
	EVENT_STACK *event = safe_malloc_aligned_memory(event_stack_pool, sizeof(EVENT_STACK), 0);
	int size = strlen("Event Stop") + 1;

	event->name = safe_malloc_aligned_memory(event_stack_pool, size, 0);
	safe_sprintf(event->name, size, "Event Stop");
	event->event_id = event_stack_id++;
	event->function = 0;
	event->stop = 1;
	event->overlay = 0;
	if (!event_stack_head)
	{
		event->next = 0;
		event->prev = 0;
		event_stack_tail = event;
		event_stack_head = event;
	}
	else
	{
		event->prev = event_stack_head;
		event_stack_head->next = event;
		event_stack_head = event;
		event->next = 0;
	}
	display_event_stack();
}

// FUNCTION: 0x477bc0
void pop_events(void (*function)(void))
{
	EVENT_STACK *event;
	EVENT_STACK *prev_event;
	EVENT_STACK *next_event;
	EVENT_STACK *current;

	if (!event_stack_head)
		return;
	event = event_stack_head;
	if (!event_stack_head->stop)
	{
		if (event_stack_head->overlay)
		{
			while (function != event->function)
			{
				event = event->prev;
				if (!event->overlay)
				{
#line 363 "\modules5\input\ev_stack.c"
					set_error_location(__FILE__, __LINE__, 0);
					error_printf("Trying to 'remove' an Event Overlay but it can't be found. Searched down to the next non-overlay %s.", event->name ? event->name : UNNAMED_EVENT);
				}
			}
			if (!event)
			{
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Trying to 'remove' an Event Overlay but it can't be found on stack");
			}
		}
		else if (function != event_stack_head->function)
			return;
	}
	clear_input_events();
	next_event = event->next;
	prev_event = event->prev;
	if (next_event)
		next_event->prev = prev_event;
	if (prev_event)
		prev_event->next = next_event;
	if (event == event_stack_head)
		event_stack_head = event_stack_head->prev;
	if (event_stack_head)
	{
		current = event_stack_head;
		while (current && current->overlay)
			current = current->prev;
		while (current)
		{
			if (current->function)
				current->function();
			current = current->next;
		}
	}
	else
		event_stack_tail = 0;
	if (event_stack_debug_output)
		display_event_stack();
	if (event->name)
		safe_free(event_stack_pool, event->name);
	safe_free(event_stack_pool, event);
}

// FUNCTION: 0x477cc0
void pop_to_stop_events(void)
{
	if (event_stack_head)
	{
		while (event_stack_head && !event_stack_head->stop)
			pop_events(event_stack_head->function);
		if (!event_stack_head)
		{
#line 532 "\modules5\input\ev_stack.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Trying to pop a stop when there isn't one");
		}
		pop_events(event_stack_head->function);
	}
	if (event_stack_debug_output)
		display_event_stack();
}

// FUNCTION: 0x477d40
void move_event_to_head(void (*function)(void))
{
	EVENT_STACK *event;
	EVENT_STACK *next_event;
	EVENT_STACK *prev_event;

	if (event_stack_head && function == event_stack_head->function)
		return;
	event = event_stack_head;
	while (function != event->function)
	{
		event = event->prev;
		if (!event)
		{
#line 570 "\modules5\input\ev_stack.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Trying to 'move' an Event to the Head but it can't be found");
		}
	}
	next_event = event->next;
	prev_event = event->prev;
	if (next_event)
		next_event->prev = prev_event;
	if (prev_event)
		prev_event->next = next_event;
	if (!event->overlay)
		clear_input_events();
	function();
	if (!event_stack_head)
	{
		event->next = 0;
		event->prev = 0;
		event_stack_tail = event;
		event_stack_head = event;
	}
	else
	{
		event->prev = event_stack_head;
		event_stack_head->next = event;
		event_stack_head = event;
		event->next = 0;
	}
	display_event_stack();
}

// FUNCTION: 0x477df0
void display_event_stack(void)
{
	EVENT_STACK *event;

	if (!event_stack_debug_output)
		return;
	event = event_stack_head;
	if (!event)
		return;
	while (event)
		event = event->prev;
}
