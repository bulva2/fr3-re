/* \modules5\sound\pc\mus.c: the music. Header name is ours; function names from FR2 where it has them. */
#ifndef MUS_H
#define MUS_H

#include <sndbank.h>

extern int get_number_of_music_tracks(SOUND_BANK bank);
extern SOUND_ID get_music_track(SOUND_BANK bank, int index);
extern int play_music_track(SOUND_ID track);
extern int stop_music_track(void);
extern int update_music_system(void);
extern void set_sound_system_music_master_volume(float volume);
extern float get_sound_system_music_master_volume(void);

#endif
