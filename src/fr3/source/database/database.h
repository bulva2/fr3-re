/* Shared by the \fr3\source\database\db_*.c readers. Header name and contents ours. */
#ifndef DATABASE_H
#define DATABASE_H

#include <string.h>
#include <linklist.h>
#include <file_tag.h>
#include <debug.h>
#include <safestr.h>

#define DATABASE_NAME_LENGTH 20
#define NUMBER_OF_TEXT_ENUMS 0x671
#define NUMBER_OF_SPEECH_SAMPLES 0xe2
#define NUMBER_OF_GAME_TYPES 12

/* enum name tables defined elsewhere; names ours */
extern char *difficulty_level_names[];
extern char *game_type_names[];
extern char *speech_sample_names[];
extern wchar_t *text_enum_names[];

extern wchar_t *char_to_wchar(wchar_t *wstring, unsigned char *string);

/* lookups in db_track.c and db_car.c */
extern struct DATABASE_TRACK_STRUCT *get_database_track_data(char *name);
extern struct DATABASE_CAR_STRUCT *get_database_car_data(char *name);

#endif
