/* \fr3\source\database\db_body.c: body database, read from cars\bodydata. Header name is ours. */
#ifndef DB_BODY_H
#define DB_BODY_H

extern void initialise_body_database(void);
extern void deinitialise_body_database(void);
extern void initialise_body_database_sub_object_ids(int database_id);

#endif
