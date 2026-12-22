/* The tyremark system (our file name): the marks tyres leave on the track, kept in a ring of pieces that belong to the sectors of
   the track. Function names are FR2's, except get_new_tyremark and update_tyremark_bounding_sphere. Original range
   0x46efb0-0x46f952. */

#include <stddef.h>
#include <string.h>
#include <3dview.h>
#include <safemem.h>
#include <tyremark.h>

#define MAXIMUM_TYREMARKS 800
#define MAXIMUM_TYREMARK_SECTORS 100
#define MAXIMUM_TYREMARK_VERTICES 16

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* one bit for each clip plane a point is outside of, see 3dobjvis.c */
#define CLIP_LEFT 0x1
#define CLIP_BOTTOM 0x2
#define CLIP_RIGHT 0x4
#define CLIP_TOP 0x8
#define CLIP_HITHER 0x20
#define CLIP_ALL 0x3f

typedef struct
{
	float x;
	float y;
	float z;
	float d;
} CLIP_PLANE;

typedef struct
{
	int skid_effect;
	int noskid_effect;
} TYREMARK_WHEEL_EFFECT;

MATRIX4 outcode_vp;
TYREMARK *tyremark_sector_list[MAXIMUM_TYREMARK_SECTORS];

extern CLIP_PLANE visibility_clip_planes[];
extern MATRIX4 visibility_view_vp;

extern void get_position_3d_relative_position(VECTOR *position, VECTOR *r);
extern void set_d3d_world_matrix(VIEWPOINT *view);
extern void set_4d_identity_matrix(VIEWPOINT *view);
extern void multiply_4d_matrix_vector(VECTOR *result, MATRIX4 *matrix, VECTOR *vector);
extern void initialise_skid_vertices(void);
extern void set_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right, RGB_COLOUR colour);
extern void move_skid_vertices(int first_vertex, VECTOR *left, VECTOR *right);
extern void skid_system_initialise_pipeline(void);
extern void skid_system_finalise_transfer(void);
extern void set_skid_system_texture(TEXTURE *texture);
extern void skid_system_transfer_points(int first_vertex, int number_of_vertices, float fade_start, float fade_end);
extern void render_skid(int first_vertex, int number_of_triangles);

void prepare_tyremark_outcode_matrix(void);
int get_tyremark_outcode(TYREMARK *bounds, int *outcode);
void update_tyremark_bounding_sphere(TYREMARK *segment);

int tyremark_system_initialised = 0;
MEMORY_POOL tyremark_memory_pool = NO_MEMORY_POOL;
int track_sectors_added = 0;
TYREMARK_WHEEL_EFFECT *surface_wheel_effect;
TEXTURE *tyremark_textures[NUMBER_OF_TYREMARK_TYPES];
int current_max_segments;
int next_segment;
TYREMARK tyremarks[MAXIMUM_TYREMARKS];

// FUNCTION: 0x46efb0
void initialise_tyremark_system(int number_of_track_surface_types)
{
	int count;

	tyremark_memory_pool = create_memory_pool("Tyremark System");
	for (count = 0; count < MAXIMUM_TYREMARKS; count++)
	{
		tyremarks[count].pred = NULL;
		tyremarks[count].first_vertex = count * MAXIMUM_TYREMARK_VERTICES;
		tyremarks[count].number_of_vertices = 0;
		tyremarks[count].sector_list = NULL;
		tyremarks[count].succ = NULL;
	}
	for (count = 0; count < NUMBER_OF_TYREMARK_TYPES; count++)
		tyremark_textures[count] = NULL;
	next_segment = 0;
	track_sectors_added = 0;
	surface_wheel_effect = safe_malloc_aligned_memory(tyremark_memory_pool, sizeof(TYREMARK_WHEEL_EFFECT) * number_of_track_surface_types, 0);
	memset(surface_wheel_effect, 0, sizeof(TYREMARK_WHEEL_EFFECT) * number_of_track_surface_types);
	initialise_skid_vertices();
	tyremark_system_initialised = 1;
}

// FUNCTION: 0x46f050
void set_tyremark_surface_wheel_effect(int surface_type, int noskid_effect, int skid_effect)
{
	surface_wheel_effect[surface_type].skid_effect = skid_effect;
	surface_wheel_effect[surface_type].noskid_effect = noskid_effect;
}

// FUNCTION: 0x46f070
int get_tyremark_surface_wheel_effect(int surface_type, int skidding)
{
	if (skidding)
		return surface_wheel_effect[surface_type].skid_effect;
	return surface_wheel_effect[surface_type].noskid_effect;
}

// FUNCTION: 0x46f090
void reset_tyremark_system(int max_segments)
{
	int count;

	for (count = 0; count < MAXIMUM_TYREMARKS; count++)
	{
		tyremarks[count].number_of_vertices = 0;
		tyremarks[count].sector_list = NULL;
		tyremarks[count].succ = NULL;
		tyremarks[count].pred = NULL;
	}
	next_segment = 0;
	current_max_segments = max_segments;
	track_sectors_added = 0;
}

// FUNCTION: 0x46f0e0
TYREMARK *get_new_tyremark(void)
{
	TYREMARK *segment = &tyremarks[next_segment];

	next_segment++;
	if (next_segment == current_max_segments)
		next_segment = 0;
	if (segment->pred)
	{
		if (segment->succ)
		{
			segment->pred->succ = segment->succ;
			segment->succ->pred = segment->pred;
		}
		else
			segment->pred->succ = NULL;
	}
	else if (segment->succ)
		segment->succ->pred = NULL;
	if (segment->sector_list && *segment->sector_list == segment)
		*segment->sector_list = segment->succ;
	segment->pred = NULL;
	return segment;
}

// FUNCTION: 0x46f170
TYREMARK *add_to_tyremark(TYREMARK *segment, VECTOR *positionl, VECTOR *positionr, RGB_COLOUR col)
{
	if (segment->number_of_vertices <= MAXIMUM_TYREMARK_VERTICES - 2)
	{
		float x = positionl->x;
		float y = positionl->y;
		float z = positionl->z;
		int index;

		segment->xmax = MAX(segment->xmax, x);
		segment->ymax = MAX(segment->ymax, y);
		segment->zmax = MAX(segment->zmax, z);
		segment->xmin = MIN(segment->xmin, x);
		segment->ymin = MIN(segment->ymin, y);
		segment->zmin = MIN(segment->zmin, z);
		update_tyremark_bounding_sphere(segment);
		col.r = segment->colour.r;
		col.g = segment->colour.g;
		col.b = segment->colour.b;
		index = segment->first_vertex + segment->number_of_vertices;
		set_skid_vertices(index, positionl, positionr, col);
		segment->number_of_vertices += 2;
		if (segment->number_of_vertices >= MAXIMUM_TYREMARK_VERTICES)
			return NULL;
		return segment;
	}
	return NULL;
}

// FUNCTION: 0x46f2b0
void move_tyremark(TYREMARK *segment, VECTOR *positionl, VECTOR *positionr)
{
	float x = positionl->x;
	float y = positionl->y;
	float z = positionl->z;
	int index;

	segment->xmax = MAX(segment->xmax, x);
	segment->ymax = MAX(segment->ymax, y);
	segment->zmax = MAX(segment->zmax, z);
	segment->xmin = MIN(segment->xmin, x);
	segment->ymin = MIN(segment->ymin, y);
	segment->zmin = MIN(segment->zmin, z);
	update_tyremark_bounding_sphere(segment);
	index = segment->first_vertex + segment->number_of_vertices - 2;
	move_skid_vertices(index, positionl, positionr);
}

// FUNCTION: 0x46f3a0
TYREMARK *start_tyremark(int effect_id, VECTOR *pos, RGB_COLOUR colour, TYREMARK **sector_skidlist)
{
	TYREMARK *new_segment = get_new_tyremark();
	float x;
	float y;
	float z;

	new_segment->succ = *sector_skidlist;
	if (*sector_skidlist)
		(*sector_skidlist)->pred = new_segment;
	*sector_skidlist = new_segment;
	new_segment->number_of_vertices = 0;
	new_segment->type = effect_id;
	new_segment->sector_list = sector_skidlist;
	new_segment->colour = colour;
	x = pos->x;
	y = pos->y;
	z = pos->z;
	new_segment->xmin = x;
	new_segment->ymin = y;
	new_segment->zmin = z;
	new_segment->xmax = x;
	new_segment->ymax = y;
	new_segment->zmax = z;
	update_tyremark_bounding_sphere(new_segment);
	return new_segment;
}

// FUNCTION: 0x46f420
void set_tyremark_texture(TEXTURE *texture, int effect_id)
{
	tyremark_textures[effect_id] = texture;
}

// FUNCTION: 0x46f430
TEXTURE *get_tyremark_texture(int effect_id)
{
	return tyremark_textures[effect_id];
}

// FUNCTION: 0x46f440
void render_tyremarks(void)
{
	int count;
	TYREMARK *segment;
	TYREMARK *tyremark_type_list[NUMBER_OF_TYREMARK_TYPES];
	VIEWPOINT vp;

	set_4d_identity_matrix(&vp);
	vp.position.x = -visual_3d_vp->position.x;
	vp.position.y = -visual_3d_vp->position.y;
	vp.position.z = -visual_3d_vp->position.z;
	vp.position.w = 1.0f;
	set_d3d_world_matrix(&vp);
	prepare_tyremark_outcode_matrix();
	skid_system_initialise_pipeline();
	for (count = 0; count < NUMBER_OF_TYREMARK_TYPES; count++)
		tyremark_type_list[count] = NULL;
	for (count = 0; count < track_sectors_added; count++)
	{
		segment = tyremark_sector_list[count];
		while (segment)
		{
			int outcode;

			if (segment->number_of_vertices > 3 && !get_tyremark_outcode(segment, &outcode))
			{
				skid_system_transfer_points(segment->first_vertex, segment->number_of_vertices, 50.0f, 75.0f);
				segment->type_succ = tyremark_type_list[segment->type];
				tyremark_type_list[segment->type] = segment;
			}
			segment = segment->succ;
		}
	}
	skid_system_finalise_transfer();
	for (count = 1; count < NUMBER_OF_TYREMARK_TYPES; count++)
	{
		segment = tyremark_type_list[count];
		set_skid_system_texture(get_tyremark_texture(count));
		while (segment)
		{
			render_skid(segment->first_vertex, segment->number_of_vertices - 2);
			segment = segment->type_succ;
		}
	}
}

// FUNCTION: 0x46f550
void prepare_tyremark_outcode_matrix(void)
{
	VECTOR pos;
	VECTOR relative_pos;

	pos.x = 0.0f;
	pos.y = 0.0f;
	pos.z = 0.0f;
	pos.w = 1.0f;
	get_position_3d_relative_position(&pos, &relative_pos);
	outcode_vp.m[0][0] = visibility_view_vp.m[0][0];
	outcode_vp.m[0][1] = visibility_view_vp.m[0][1];
	outcode_vp.m[0][2] = visibility_view_vp.m[0][2];
	outcode_vp.m[0][3] = visibility_view_vp.m[0][3];
	outcode_vp.m[1][0] = visibility_view_vp.m[1][0];
	outcode_vp.m[1][1] = visibility_view_vp.m[1][1];
	outcode_vp.m[1][2] = visibility_view_vp.m[1][2];
	outcode_vp.m[1][3] = visibility_view_vp.m[1][3];
	outcode_vp.m[2][0] = visibility_view_vp.m[2][0];
	outcode_vp.m[2][1] = visibility_view_vp.m[2][1];
	outcode_vp.m[2][2] = visibility_view_vp.m[2][2];
	outcode_vp.m[2][3] = visibility_view_vp.m[2][3];
	outcode_vp.m[3][0] = relative_pos.x;
	outcode_vp.m[3][1] = relative_pos.y;
	outcode_vp.m[3][2] = relative_pos.z;
	outcode_vp.m[3][3] = 1.0f;
}

// FUNCTION: 0x46f640
int get_tyremark_outcode(TYREMARK *bounds, int *outcode)
{
	static VECTOR box[8];
	int bound_count;
	int object_outcode;
	int object_outcode2;

	box[0].x = bounds->xmin;
	box[0].y = bounds->ymin;
	box[0].z = bounds->zmin;
	box[0].w = 1.0f;
	box[1].x = bounds->xmin;
	box[1].y = bounds->ymin;
	box[1].z = bounds->zmax;
	box[1].w = 1.0f;
	box[2].x = bounds->xmin;
	box[2].y = bounds->ymax;
	box[2].z = bounds->zmin;
	box[2].w = 1.0f;
	box[3].x = bounds->xmin;
	box[3].y = bounds->ymax;
	box[3].z = bounds->zmax;
	box[3].w = 1.0f;
	box[4].x = bounds->xmax;
	box[4].y = bounds->ymin;
	box[4].z = bounds->zmin;
	box[4].w = 1.0f;
	box[5].x = bounds->xmax;
	box[5].y = bounds->ymin;
	box[5].z = bounds->zmax;
	box[5].w = 1.0f;
	box[6].x = bounds->xmax;
	box[6].y = bounds->ymax;
	box[6].z = bounds->zmin;
	box[6].w = 1.0f;
	box[7].x = bounds->xmax;
	box[7].y = bounds->ymax;
	box[7].z = bounds->zmax;
	box[7].w = 1.0f;
	object_outcode = CLIP_ALL;
	object_outcode2 = 0;
	for (bound_count = 0; bound_count < 8; bound_count++)
	{
		int this_outcode;
		VECTOR rel;
		float value;

		multiply_4d_matrix_vector(&rel, &outcode_vp, &box[bound_count]);
		this_outcode = 0;
		value = rel.x * visibility_clip_planes[0].x + rel.z * visibility_clip_planes[0].z;
		if (value < visibility_clip_planes[0].d)
			this_outcode |= CLIP_LEFT;
		value = rel.x * visibility_clip_planes[1].x + rel.z * visibility_clip_planes[1].z;
		if (value < visibility_clip_planes[1].d)
			this_outcode |= CLIP_RIGHT;
		value = rel.y * visibility_clip_planes[2].y + rel.z * visibility_clip_planes[2].z;
		if (value < visibility_clip_planes[2].d)
			this_outcode |= CLIP_BOTTOM;
		value = rel.y * visibility_clip_planes[3].y + rel.z * visibility_clip_planes[3].z;
		if (value < visibility_clip_planes[3].d)
			this_outcode |= CLIP_TOP;
		if (rel.z * visibility_clip_planes[4].z < visibility_clip_planes[4].d)
			this_outcode |= CLIP_HITHER;
		object_outcode2 |= this_outcode;
		object_outcode &= this_outcode;
	}
	*outcode = object_outcode2;
	return object_outcode;
}

// FUNCTION: 0x46f870
void insert_sector_tyremarks(TYREMARK *sector_segment)
{
	if (sector_segment)
		tyremark_sector_list[track_sectors_added++] = sector_segment;
}

// FUNCTION: 0x46f890
void clear_sector_tyremarks(void)
{
	track_sectors_added = 0;
}

// FUNCTION: 0x46f8a0
void update_tyremark_bounding_sphere(TYREMARK *segment)
{
	float xmax;
	float zmax;
	float ymin;
	float zmin;
	float xmin = segment->xmin;
	float ymax;
	VECTOR centre;
	VECTOR maximum;

	ymin = segment->ymin;
	zmin = segment->zmin;
	xmax = segment->xmax;
	ymax = segment->ymax;
	zmax = segment->zmax;
	maximum.x = xmax;
	maximum.y = ymax;
	maximum.z = zmax;
	maximum.w = 1.0f;
	centre.x = xmin + xmax;
	centre.y = ymin + ymax;
	centre.z = zmin + zmax;
	centre.w = 1.0f + 1.0f;
	centre.x *= 0.5f;
	centre.y *= 0.5f;
	centre.z *= 0.5f;
	centre.w *= 0.5f;
	segment->centre.x = centre.x;
	segment->centre.y = centre.y;
	segment->centre.z = centre.z;
	segment->centre.w = centre.w;
	segment->radius = vector_xyz_range(&centre, &maximum);
}
