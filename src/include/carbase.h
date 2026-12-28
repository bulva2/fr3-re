/* \fr3\source\database\db_car.c: the database of cars. What a car consists of is in db_car.h. Header name is ours. */
#ifndef CARBASE_H
#define CARBASE_H

#include <ent_data.h>
#include <linklist.h>

extern void initialise_car_database(void);
extern void deinitialise_car_database(void);
extern DATABASE_CAR *get_database_car_data(char *name);
extern LINKED_LIST *get_car_database(void);
extern int get_number_of_items_in_car_database(void);
extern float get_car_database_car_performance(DATABASE_CAR *car_data, int type);
extern int get_car_short_text_enum(int text_enum);

#endif
