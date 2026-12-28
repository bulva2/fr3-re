/* \modules5\maths\random.c: the random number generator. Header name is ours; names from FR2. */
#ifndef RANDOM_H
#define RANDOM_H

extern int random_number_seed;

/* the seed of a second generator (src/unnamed/at4f7a40.c) */
extern int game_random_number_seed;

extern void initialise_random_number_generator(void);
extern void set_random_number_seed(int seed);
extern int get_random_number_seed(void);

#endif
