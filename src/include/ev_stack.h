/* \modules5\input\ev_stack.c: the stack of event functions. Header name is ours. */
#ifndef EV_STACK_H
#define EV_STACK_H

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

extern void initialise_event_stack(void);
extern EVENT_STACK *get_event_stack_head(void);

#endif
