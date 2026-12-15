/* The music playlist. Header name and function names are ours. */
#ifndef PLAYLIST_H
#define PLAYLIST_H

#include <sndbank.h>

extern void initialise_music_playlist_system(void);
extern void deinitialise_music_playlist_system(void);
extern void create_music_playlist(int size);
extern void destroy_music_playlist(void);
extern void clear_music_playlist(void);
extern void add_track_to_music_playlist(SOUND_ID track, int groups);
extern void add_bank_to_music_playlist(SOUND_BANK bank, int groups);
extern void shuffle_music_playlist(void);
extern int play_next_music_playlist_track(int groups);

#endif
