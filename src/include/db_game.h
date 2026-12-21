/* \fr3\source\database\db_game.c: the rules of the game types. Header name is ours. */
#ifndef DB_GAME_H
#define DB_GAME_H

#define GAMEPLAY_NAME_LENGTH 32

typedef struct DATABASE_GAMEPLAY_STRUCT
{
	char name[GAMEPLAY_NAME_LENGTH];
	char icon_filename[GAMEPLAY_NAME_LENGTH];
	int game_type;
	int unlocked;
	int min_cars;
	int max_cars;
	int max_laps;
	int multiplayer;
	int cup_text;
	int ingame_text;
	int help_text;
	int howto_text;
	int description_text;
	int speech_type;
} DATABASE_GAMEPLAY_STRUCT;

typedef DATABASE_GAMEPLAY_STRUCT DATABASE_GAMEPLAY;

extern DATABASE_GAMEPLAY *get_database_gameplay_data(char *name);

#endif
