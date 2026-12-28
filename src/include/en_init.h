/* The parts of the entity system that en_main.c starts, starts again and shuts down. Header name is ours. */
#ifndef EN_INIT_H
#define EN_INIT_H

extern void deinitialise_entity_databases(void);
extern void deinitialise_entity_functions(void);
extern void deinitialise_entity_message_responses(void);
extern void initialise_entity_databases(void);
extern void initialise_entity_functions(void);
extern void initialise_entity_message_responses(void);
extern void reinitialise_entity_databases(void);
extern void reinitialise_entity_functions(void);
extern void reinitialise_entity_message_responses(void);

#endif
