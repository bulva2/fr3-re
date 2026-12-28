/* \modules5\sound: the music playlist, the tracks that are played one after another. File and names are ours. */

#include <memalloc.h>
#include <safemem.h>
#include <mus.h>
#include <playlist.h>
#include <random.h>

#define MUSIC_TRACK_GROUP_ALL -1

/* A track and the groups (bits) it belongs to. */
typedef struct
{
	int groups;
	SOUND_ID track;
} MUSIC_PLAYLIST_ENTRY;

typedef struct
{
	MUSIC_PLAYLIST_ENTRY *entries;
	int count;
	int size;
	int index;
} MUSIC_PLAYLIST;

MEMORY_POOL music_playlist_memory_pool = NO_MEMORY_POOL;
int music_playlist_system_initialised = 0;

MUSIC_PLAYLIST music_playlist;

// FUNCTION: 0x471f20
void initialise_music_playlist_system(void)
{
	music_playlist_memory_pool = create_memory_pool("Music Playlist System");
	music_playlist.entries = 0;
	music_playlist.count = 0;
	music_playlist.size = 0;
	music_playlist.index = 0;
	music_playlist_system_initialised = 1;
}

// FUNCTION: 0x471f60
void deinitialise_music_playlist_system(void)
{
	music_playlist_system_initialised = 0;
}

// FUNCTION: 0x471f70
void create_music_playlist(int size)
{
	music_playlist.entries = safe_malloc_aligned_memory(music_playlist_memory_pool, size * sizeof(MUSIC_PLAYLIST_ENTRY), 0);
	music_playlist.size = size;
	music_playlist.count = 0;
	music_playlist.index = 0;
}

// FUNCTION: 0x471fb0
void destroy_music_playlist(void)
{
	if (music_playlist.entries)
		safe_free(music_playlist_memory_pool, music_playlist.entries);
	music_playlist.entries = 0;
	music_playlist.count = 0;
	music_playlist.size = 0;
	music_playlist.index = 0;
}

// FUNCTION: 0x471ff0
void clear_music_playlist(void)
{
	music_playlist.count = 0;
	music_playlist.index = 0;
}

// FUNCTION: 0x472010
void add_track_to_music_playlist(SOUND_ID track, int groups)
{
	int index = music_playlist.count;

	music_playlist.entries[index].track = track;
	if (!groups)
		music_playlist.entries[index].groups = MUSIC_TRACK_GROUP_ALL;
	else
		music_playlist.entries[index].groups = groups;
	music_playlist.count++;
}
// FUNCTION: 0x472050
void add_bank_to_music_playlist(SOUND_BANK bank, int groups)
{
	int count = get_number_of_music_tracks(bank);
	int loop;

	for (loop = 0; loop < count; loop++)
		add_track_to_music_playlist(get_music_track(bank, loop), groups);
}

// FUNCTION: 0x472080
void shuffle_music_playlist(void)
{
	int count = music_playlist.count;
	int loop;

	for (loop = 0; loop < count; loop++)
	{
		MUSIC_PLAYLIST_ENTRY entry;
		int other;

		random_number_seed = random_number_seed * 1103515245 + 12345;
		other = ((random_number_seed >> 16) & 0x7fff) % count;
		entry.track = music_playlist.entries[loop].track;
		entry.groups = music_playlist.entries[loop].groups;
		music_playlist.entries[loop].track = music_playlist.entries[other].track;
		music_playlist.entries[loop].groups = music_playlist.entries[other].groups;
		music_playlist.entries[other].track = entry.track;
		music_playlist.entries[other].groups = entry.groups;
	}
}

// FUNCTION: 0x472110
int play_next_music_playlist_track(int groups)
{
	int count = music_playlist.count;
	int loop = 0;

	do
	{
		int index = music_playlist.index;
		MUSIC_PLAYLIST_ENTRY *entry;
		SOUND_ID track;

		music_playlist.index++;
		if (music_playlist.index >= count)
			music_playlist.index = 0;
		entry = &music_playlist.entries[index];
		track = entry->track;
		if (entry->groups & groups && get_sound_id_valid(track))
			return play_music_track(track);
		loop++;
	} while (loop <= count);

	return 0;
}
