/* \fr3\source\database\db_tyre.c: the sounds of a tyre. Header name is ours. */
#ifndef DB_TYRE_H
#define DB_TYRE_H

#include "database.h"
#include "car_parts.h"

extern TYRE_SOUND_INFO *get_tyre_sound_info(DATABASE_TYRE *tyre);
extern float get_tyre_sound_value(DATABASE_TYRE *tyre, int type, float x);

extern void initialise_tyre_database(void);
extern void deinitialise_tyre_database(void);
extern void initialise_tyre_database(void);
extern void deinitialise_tyre_database(void);

#endif
