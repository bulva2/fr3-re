/* Object 346 (file name unknown): moves a mobile entity's interpolant along the track to the point nearest its position.
   FR2's update_mobile_interpolant_and_vertex, with its locals. */

#include <entity.h>
#include <vector.h>

typedef struct
{
	LIST_LINK update_link;
	int sub_type;
	short physics_index;
	short vertex;
	VIEWPOINT viewpoint;
	char data_54[0x10];
	float total_interpolant;
	float interpolant;
	float previous_total_interpolant;
	float previous_interpolant;
} MOBILE_ENTITY;

typedef struct
{
	VECTOR *vertices;
	char data_4[0x20];
	float *vertex_interpolants;
	char data_28[0x18];
	float vertex_distance;
	char data_44[0x50];
	int number_of_vertices;
} TRACK_PHYSICS_DATA;

typedef struct
{
	char data_0[0x208];
	int vertex;
	char data_20c[0x18];
	float total_interpolant;
	float interpolant;
	char data_22c[0xf0];
} PHYSICS_OBJECT;

extern TRACK_PHYSICS_DATA *do_not_use_externd_ai_track;
extern PHYSICS_OBJECT car_states[];
extern void get_tangent_on_centre_line_at_param(float interpolant, int vertex, VECTOR *tangent);
extern float normalise_interpolant(float interpolant);
extern int calc_current_vertex(float interpolant, int vertex);

// FUNCTION: 0x4d2810
void update_mobile_interpolant_and_vertex(ENTITY *en)
{
	/* source uncertain (docs/uncertain-matches.md): the zeros in next_vertex_interpolant and num_track_vertices are never read */
	float prev_vertex_interpolant;
	VECTOR delta;
	float delta_vertex_distance;
	float next_vertex_interpolant = 0.0f;
	TRACK_PHYSICS_DATA *physics_data;
	int prev_vertex;
	int next_vertex;
	int num_track_vertices = 0;
	float dot;
	PHYSICS_OBJECT *object;
	float ratio;
	float delta_interpolant;
	VECTOR prev_vertex_pos;
	float interpolant;
	float start_interpolant;
	float total_interpolant;
	VECTOR tangent;
	VECTOR *position;
	MOBILE_ENTITY *data;

	physics_data = do_not_use_externd_ai_track;
	data = en->data;
	position = &data->viewpoint.position;
	total_interpolant = data->total_interpolant;
	num_track_vertices = physics_data->number_of_vertices;
	interpolant = data->interpolant;
	start_interpolant = interpolant;
	data->previous_total_interpolant = total_interpolant;
	((MOBILE_ENTITY *)en->data)->previous_interpolant = interpolant;
	prev_vertex = ((MOBILE_ENTITY *)en->data)->vertex;
	prev_vertex_pos.x = physics_data->vertices[prev_vertex].x;
	prev_vertex_pos.y = physics_data->vertices[prev_vertex].y;
	prev_vertex_pos.z = physics_data->vertices[prev_vertex].z;
	prev_vertex_pos.w = physics_data->vertices[prev_vertex].w;
	if (prev_vertex + 1 >= num_track_vertices)
		next_vertex = prev_vertex + 1 - num_track_vertices;
	else
		next_vertex = prev_vertex + 1;
	get_tangent_on_centre_line_at_param(start_interpolant, prev_vertex, &tangent);
	delta.x = position->x - prev_vertex_pos.x;
	delta.y = position->y - prev_vertex_pos.y;
	delta.z = position->z - prev_vertex_pos.z;
	delta.w = position->w - prev_vertex_pos.w;
	dot = vector_xyz_dot_product_function(&delta, &tangent);
	prev_vertex_interpolant = do_not_use_externd_ai_track->vertex_interpolants[prev_vertex];
	next_vertex_interpolant = do_not_use_externd_ai_track->vertex_interpolants[next_vertex];
	if (next_vertex_interpolant < prev_vertex_interpolant)
		next_vertex_interpolant += 1.0f;
	delta_vertex_distance = do_not_use_externd_ai_track->vertex_distance;
	ratio = dot;
	ratio /= delta_vertex_distance;
	if (ratio < -0.001)
		ratio = -0.001f;
	else
		ratio = ratio > 1.001f ? 1.001f : ratio;
	interpolant = (next_vertex_interpolant - prev_vertex_interpolant) * ratio + prev_vertex_interpolant;
	interpolant = normalise_interpolant(interpolant);
	delta_interpolant = interpolant - ((MOBILE_ENTITY *)en->data)->previous_interpolant;
	if (delta_interpolant > 0.5f)
		delta_interpolant -= 1.0f;
	if (delta_interpolant < -0.5)
		delta_interpolant += 1.0f;
	total_interpolant += delta_interpolant;
	((MOBILE_ENTITY *)en->data)->total_interpolant = total_interpolant;
	((MOBILE_ENTITY *)en->data)->interpolant = interpolant;
	next_vertex = calc_current_vertex(((MOBILE_ENTITY *)en->data)->interpolant, prev_vertex);
	((MOBILE_ENTITY *)en->data)->vertex = next_vertex;
	if (((MOBILE_ENTITY *)en->data)->physics_index > -1)
	{
		object = &car_states[((MOBILE_ENTITY *)en->data)->physics_index];
		if (object)
		{
			object->interpolant = interpolant;
			object->total_interpolant = total_interpolant;
			object->vertex = next_vertex;
		}
	}
}
