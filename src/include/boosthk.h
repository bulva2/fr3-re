/* \fr3\source\controls\controls.c: the functions called when a car uses its boost. Header name is ours. */
#ifndef BOOSTHK_H
#define BOOSTHK_H

#include <entity.h>

extern void model_events(void);
extern void call_boost_start_function(ENTITY *car);
extern void call_boost_stop_function(ENTITY *car);
extern void call_boost_use_function(ENTITY *car);

#endif
