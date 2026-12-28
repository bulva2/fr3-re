/* at49a440.c: the quick race. Header name is ours. */
#ifndef AT49A440_H
#define AT49A440_H

extern void initialise_quick_race(int *p);
extern void deinitialise_quick_race(int *p);
extern void advance_quick_race(int *p);
extern char *get_quick_race_name(int *p);

#endif
