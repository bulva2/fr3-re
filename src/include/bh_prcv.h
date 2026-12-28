/* behave\bh_prcv.c: what a computer driver perceives. The header name is ours, the function names FR2's where it has them. */
#ifndef BH_PRCV_H
#define BH_PRCV_H

#include <ai.h>
#include <entity.h>

typedef enum
{
	NEAREST_CAR_SEARCH_TYPE_INVALID,
	NEAREST_CAR_SEARCH_TYPE_AHEAD,
	NEAREST_CAR_SEARCH_TYPE_BEHIND
} NEAREST_CAR_SEARCH_TYPES;

extern float get_maximum_corner_speed(ENTITY *car_en, float radius, int vertex);
extern float get_smallest_lookahead_acceleration(ENTITY *car_en, int *target_vertex, float *target_distance, float lookahead_distance,
	float dcc_avail, float time_to_max_braking, float radius_modifier);
extern void calc_braking_time_and_distance(ENTITY *en, float current_speed, float target_speed, float max_dcc, float dcc_avail,
	float time_to_max_braking, float *lookahead_time, float *lookahead_distance);
extern float bh_calc_direction_dp(ENTITY *car_en);
extern float get_car_offset_from_centre_line(ENTITY *car_en);
extern float get_shortest_track_distance_between_cars(ENTITY *en, ENTITY *en_ahead);
extern float get_track_distance_between_car_and_car_ahead(ENTITY *en, ENTITY *en_ahead);
extern void get_car_dimensions_on_track(ENTITY *car_en, float *width, float *length);
extern ENTITY *get_nearest_car_to_car(ENTITY *car_en, NEAREST_CAR_SEARCH_TYPES search_type);
extern float get_obstacle_approach_speed(ENTITY *car_en, ENTITY *obstacle);
extern int find_nearest_approach(ENTITY *car_en, ENTITY *obstacle, AI_PERCEPTION *car_perceptions, float *time_until_nearest_approach,
	float *relative_speed);
extern void calculate_normal_acceleration_data(ENTITY *car_en, AI_PERCEPTION *perceptions);
extern int get_obstacle_and_best_gap_ahead(ENTITY *car_en, AI_PERCEPTION *perceptions);
extern int get_car_inside_chosen_gap(ENTITY *car_en, AI_PERCEPTION *perceptions);

#endif
