/* db_comp.c: the database of competitions. The types are in db_comp.h. Header name is ours. */
#ifndef COMPBASE_H
#define COMPBASE_H

#include <db_comp.h>

extern void initialise_competition_database(void);
extern void deinitialise_competition_database(void);
extern int get_number_of_competitions(void);
extern DATABASE_COMPETITION *get_database_competition_data(char *name);

#endif
