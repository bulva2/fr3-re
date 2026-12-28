/* tracklin.c: the racing line that is drawn on the track */

#ifndef TRACKLIN_H
#define TRACKLIN_H

#include <rgb.h>
#include <vector.h>

struct TEXTURE_STRUCT;

typedef int (*CALC_VERTEX_FUNCTION)(float interpolant, int vertex);
typedef void (*POSITION_FUNCTION)(float interpolant, int vertex, float offset, VECTOR *position);
typedef float (*FIND_INTERPOLANT_FUNCTION)(VECTOR *position, int first_vertex, int last_vertex);

extern void initialise_track_racing_line_system(CALC_VERTEX_FUNCTION calc_vertex_function, POSITION_FUNCTION position_function,
	FIND_INTERPOLANT_FUNCTION find_interpolant_function);
extern void set_track_racing_line_colour(RGB_COLOUR colour);
extern void set_track_racing_line_texture(struct TEXTURE_STRUCT *texture);
extern struct TEXTURE_STRUCT *get_track_racing_line_texture(void);
extern void initialise_track_racing_line(float spline_total_length, int number_of_vertices);
extern void deinitialise_track_racing_line(void);
extern void draw_track_racing_line(VECTOR *position);

#endif
