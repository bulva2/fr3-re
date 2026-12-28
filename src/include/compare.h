/* obj514.c: the comparisons bubble_sort (obj514.h) sorts triggers and cars with. Header name is ours. */
#ifndef COMPARE_H
#define COMPARE_H

#include <entity.h>

extern int compare_car_interpolants(ENTITY **a, ENTITY **b);
extern int compare_car_race_positions(ENTITY **a, ENTITY **b);
extern int compare_competition_stage_cars(ENTITY **a, ENTITY **b);
extern int compare_trigger_values(ENTITY **a, ENTITY **b);

#endif
