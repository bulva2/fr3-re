/* \fr3\source\unlock\unlock.c: setting up the list of what can be unlocked, and saving it. Header name is ours. */
#ifndef UNLKINIT_H
#define UNLKINIT_H

extern void initialise_unlocking_list(void);
extern void deinitialise_unlocking_list(void);
extern void add_unlocking_list_to_save_list(void);

#endif
