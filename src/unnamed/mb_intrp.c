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

extern TRACK_PHYSICS_DATA *data_8f9e70;
extern PHYSICS_OBJECT data_8ecfa8[];
extern void func_529960(float interpolant, int vertex, VECTOR *tangent);
extern float func_42af00(float interpolant);
extern int func_528750(float interpolant, int vertex);

// FUNCTION: 0x4d2810
void update_mobile_interpolant_and_vertex(ENTITY *en)
{
	MOBILE_ENTITY *data = en->data;
	int prev_vertex;
	float dot;
	float start_interpolant;
	TRACK_PHYSICS_DATA *physics_data;
	float prev_vertex_interpolant;
	VECTOR *position;
	int next_vertex;
	int num_track_vertices;
	float interpolant;
	VECTOR tangent;
	float total_interpolant;
	PHYSICS_OBJECT *object;
	float ratio;
	VECTOR delta;
	float previous_interpolant;
	float delta_interpolant;
	VECTOR prev_vertex_pos;
	float next_vertex_interpolant;

	position = &data->viewpoint.position;
	total_interpolant = data->total_interpolant;
	previous_interpolant = data->interpolant;
	physics_data = data_8f9e70;
	start_interpolant = previous_interpolant;
	num_track_vertices = physics_data->number_of_vertices;
	data->previous_total_interpolant = total_interpolant;
	((MOBILE_ENTITY *)en->data)->previous_interpolant = previous_interpolant;
	prev_vertex = ((MOBILE_ENTITY *)en->data)->vertex;
	prev_vertex_pos.x = physics_data->vertices[prev_vertex].x;
	prev_vertex_pos.y = physics_data->vertices[prev_vertex].y;
	prev_vertex_pos.z = physics_data->vertices[prev_vertex].z;
	prev_vertex_pos.w = physics_data->vertices[prev_vertex].w;
	next_vertex = prev_vertex + 1;
	if (next_vertex >= num_track_vertices)
		next_vertex -= num_track_vertices;
	func_529960(start_interpolant, prev_vertex, &tangent);
	delta.x = position->x - prev_vertex_pos.x;
	delta.y = position->y - prev_vertex_pos.y;
	delta.z = position->z - prev_vertex_pos.z;
	delta.w = position->w - prev_vertex_pos.w;
	dot = vector_xyz_dot_product_function(&delta, &tangent);
	prev_vertex_interpolant = data_8f9e70->vertex_interpolants[prev_vertex];
	next_vertex_interpolant = data_8f9e70->vertex_interpolants[next_vertex];
	if (next_vertex_interpolant < prev_vertex_interpolant)
		next_vertex_interpolant += 1.0f;
	ratio = dot / data_8f9e70->vertex_distance;
	if (ratio < -0.001)
		ratio = -0.001f;
	else
		ratio = ratio > 1.001f ? 1.001f : ratio;
	interpolant = (next_vertex_interpolant - prev_vertex_interpolant) * ratio + prev_vertex_interpolant;
	interpolant = func_42af00(interpolant);
	delta_interpolant = interpolant - ((MOBILE_ENTITY *)en->data)->previous_interpolant;
	if (delta_interpolant > 0.5f)
		delta_interpolant -= 1.0f;
	if (delta_interpolant < -0.5)
		delta_interpolant += 1.0f;
	total_interpolant += delta_interpolant;
	((MOBILE_ENTITY *)en->data)->total_interpolant = total_interpolant;
	((MOBILE_ENTITY *)en->data)->interpolant = interpolant;
	next_vertex = func_528750(((MOBILE_ENTITY *)en->data)->interpolant, prev_vertex);
	((MOBILE_ENTITY *)en->data)->vertex = next_vertex;
	if (((MOBILE_ENTITY *)en->data)->physics_index > -1)
	{
		object = &data_8ecfa8[((MOBILE_ENTITY *)en->data)->physics_index];
		if (object)
		{
			object->interpolant = interpolant;
			object->total_interpolant = total_interpolant;
			object->vertex = next_vertex;
		}
	}
}
