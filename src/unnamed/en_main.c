/* Entity system start-up and shut-down, en_main.c (our names; FR3-only file name unknown).
   Each one ends in the matching en_msgs.c function (FR2 names). */

extern void initialise_entity_heap(void);
extern void initialise_entity_databases(void);
extern void initialise_entity_functions(void);
extern void initialise_entity_type_names(void);
extern void initialise_list_type_names(void);
extern void initialise_entity_message_responses(void);
extern void reinitialise_entity_heap(void);
extern void reinitialise_entity_databases(void);
extern void deinitialise_entity_databases(void);
extern void reinitialise_entity_functions(void);
extern void reinitialise_entity_message_responses(void);
extern void deinitialise_entity_heap(void);
extern void deinitialise_entity_functions(void);
extern void deinitialise_entity_type_names(void);
extern void deinitialise_list_type_names(void);
extern void deinitialise_entity_message_responses(void);

// FUNCTION: 0x4ee680
void initialise_entity_system(void)
{
	initialise_entity_heap();
	initialise_entity_databases();
	initialise_entity_functions();
	initialise_entity_type_names();
	initialise_list_type_names();
	initialise_entity_message_responses();
}

// FUNCTION: 0x4ee6a0
void reinitialise_entity_system(void)
{
	reinitialise_entity_heap();
	reinitialise_entity_databases();
	reinitialise_entity_functions();
	reinitialise_entity_message_responses();
}

// FUNCTION: 0x4ee6c0
void deinitialise_entity_system(void)
{
	deinitialise_entity_heap();
	deinitialise_entity_databases();
	deinitialise_entity_functions();
	deinitialise_entity_type_names();
	deinitialise_list_type_names();
	deinitialise_entity_message_responses();
}
