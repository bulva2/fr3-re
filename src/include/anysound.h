/* anysound.c: sounds anything can make (bangs of the exhaust, hit cones), each with a ring of sound groups that are played in turn, one
   group for each player. Header name is ours. */
#ifndef ANYSOUND_H
#define ANYSOUND_H

#include <sndbank.h>
#include <vector.h>

typedef struct ANY_SOUND_STRUCT ANY_SOUND;

extern void initialise_any_sounds(int number_of_players);
extern void deinitialise_any_sounds(void);
extern SOUND_BANK *get_cached_sound_bank(char *name);
extern void reset_sound_bank_cache(void);
extern void load_any_sound(int type, SOUND_BANK bank, int number_of_sounds);
extern void play_any_sound(int type, VECTOR *position, VECTOR *velocity, float volume);
extern ANY_SOUND *start_any_sound(int type);
extern ANY_SOUND *update_any_sound(ANY_SOUND *sound, VECTOR *position, VECTOR *velocity, float volume);
extern ANY_SOUND *stop_any_sound(ANY_SOUND *sound);

#endif
