/* translat.c: loading the language database; its texts are in translat.h. Header name is ours. */
#ifndef LANGBASE_H
#define LANGBASE_H

#include <stddef.h>

extern void allocate_language_database(void);
extern void free_language_database(void);
extern void initialise_language_database(int language);
extern void deinitialise_language_database(void);
extern wchar_t *get_text_with_number(int type, int number);
extern int get_current_language(void);
extern int get_language_database_initialised(void);

#endif
