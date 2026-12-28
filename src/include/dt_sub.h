/* dt_sub.c: the director's subjects, the cars its cameras follow. Header name is ours. */
#ifndef DT_SUB_H
#define DT_SUB_H

#include <entity.h>
#include <vector.h>

extern ENTITY *get_director_default_subject(ENTITY *director);
extern VECTOR get_director_subject_position(ENTITY *car);

#endif
