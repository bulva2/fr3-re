/* The databases that only databases.c starts and shuts down: engines, gearboxes and setups; and the walk over the car bodies, which
   does nothing in the final game. Header name is ours. */
#ifndef DATABASS_H
#define DATABASS_H

extern void initialise_engine_database(void);
extern void deinitialise_engine_database(void);
extern void initialise_gearbox_database(void);
extern void deinitialise_gearbox_database(void);
extern void initialise_setup_database(void);
extern void deinitialise_setup_database(void);
extern void walk_body_database(void);

#endif
