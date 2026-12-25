/* \fr3\source\ai_track\ai_track.c: the racing line, centre line, pit lane and garage line of the track being raced on.
   Header name is ours; function names are FR2's where it has them. */
#ifndef AI_TRACK_H
#define AI_TRACK_H

#include <vector.h>

/* Member names are ours, except the last ones and num_vecs, num_pitlane_vecs and num_garage_line_vecs (FR2). */
typedef struct
{
	VECTOR *positions;			/* the centre line */
	VECTOR *normals;
	VECTOR *tangents;
	VECTOR *pitlane_positions;
	VECTOR *garage_line_positions;
	VECTOR pit_sphere_position;
	float *interpolants;
	float *widths;
	float *racing_line_offsets;
	float *radii;
	float *cambers;
	float *pitlane_interpolants;
	float *garage_line_interpolants;
	float vertex_spacing;
	float number_of_vertices;		/* num_vecs as a float */
	float length;
	float one_over_length;
	float pitlane_length;
	float pit_speed_limit;
	float garage_line_length;
	float ai_pit_start_interpolant;
	float ai_pit_end_interpolant;
	float ai_query_interpolant;
	float player_pit_start_interpolant;	/* never set here */
	float player_pit_end_interpolant;
	float garage_stop_interpolant;
	float speed_limit_zone_interpolant;
	float garage_start_interpolant;
	float garage_end_interpolant;
	float garage_width;
	float track_edge_modifier;
	float flying_lap_start_interpolant;
	float data_8c;
	float pit_sphere_radius;
	int num_vecs;
	int num_pitlane_vecs;
	int num_garage_line_vecs;
	int invert_garage_line;
	int direction;				/* 1, or -1 for a reversed track */
	int pole_position_offset_sign_shift;
} AI_TRACK;

extern AI_TRACK *do_not_use_externd_ai_track;

extern void load_ai_track(char *track_name);
extern void unload_ai_track(void);
extern int calc_current_vertex(float interpolant, int start_vertex);
extern int calc_current_pit_vertex(float interpolant, int start_vertex);
extern int calc_current_garage_line_vertex(float interpolant, int start_vertex);
extern void get_position_on_racing_line_from_param(float param, int start_vertex, VECTOR *position);
extern void get_position_with_offset_on_racing_line(float param, int start_vertex, float offset, VECTOR *position, int limiting_flag);
extern void get_unconstrained_position_with_offset_on_racing_line(float param, int start_vertex, float offset, VECTOR *position);
extern void get_tangent_on_racing_line_at_param(float param, int start_vertex, VECTOR *tangent);
extern void get_normal_on_racing_line_at_param(float param, int start_vertex, VECTOR *normal);
extern void get_position_on_centre_line_from_param(float param, int start_vertex, VECTOR *position);
extern void get_position_with_offset_on_centre_line(float param, int start_vertex, float offset, VECTOR *position);
extern void get_normal_on_centre_line_at_param(float param, int start_vertex, VECTOR *normal);
extern void get_tangent_on_centre_line_at_param(float param, int start_vertex, VECTOR *tangent);
extern void get_position_on_pitlane_from_param(float param, VECTOR *position);
extern void get_tangent_on_pitlane_at_param(float param, VECTOR *tangent);
extern void get_normal_on_pitlane_at_param(float param, VECTOR *normal);
extern void get_position_on_garage_line_from_param(float param, VECTOR *position);
extern float get_racing_line_offset_from_interpolant(float param, int start_vertex);
extern float get_offset_from_centre_line_from_interpolant_and_position(float interpolant, VECTOR *position);
extern float get_offset_from_racing_line(float interpolant, int current_vertex, VECTOR *position);
extern float get_distance_along_track_from_interpolant(float interpolant);
extern float get_interpolant_from_distance_along_track(float distance, int normalised);
extern float get_radius_at_param(float param, int start_vertex);
extern float find_interpolant_on_track_for_point(VECTOR *point, int start_vertex, int end_vertex);
extern float get_track_length_from_track_file(char *track_name);
extern int get_track_reverse_flag_from_track_file(char *track_name);		/* name ours */

#endif
