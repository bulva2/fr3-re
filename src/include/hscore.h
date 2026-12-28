/* \fr3\source\hscore\hscore.c: the best lap times, five for each track and car group in every driver profile. Header name is ours. */
#ifndef HSCORE_H
#define HSCORE_H

#include <db_track.h>
#include <stddef.h>

extern void initialise_highscore_tables(void);
extern void set_track_database_highscores(int profile_index);
extern void reset_highscore_tables(int profile_index);
extern void clear_highscore_flags(void);
extern void set_default_highscores(void);
extern void deinitialise_highscore_tables(void);
extern int insert_highscore_into_highscore_table(TRACK_HIGHSCORES *highscores, wchar_t *name, int car_name_enum, int car_group, int score);
extern int get_number_of_highscore_tracks(void);

#endif
