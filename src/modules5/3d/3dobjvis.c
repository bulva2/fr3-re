/* \modules5\3d\3dobjvis.c: what of a 3d object is inside the view: the clip planes of the view cone, sphere and box tests.
   Names are FR2's; FR3 added get_position_3d_view_position and is_3d_sphere_visible (names ours). Original range 0x43ebc0-0x43f40f. */

#include <stddef.h>
#include <math.h>
#include <3dview.h>
#include <obj3d.h>

typedef enum
{
	OBJECT_3D_VISIBITY_ILLEGAL,
	OBJECT_3D_COMPLETELY_VISIBLE,
	OBJECT_3D_PARTIALLY_VISIBLE,
	OBJECT_3D_NOT_VISIBLE
} OBJECT_3D_VISIBILITY;

#define NUMBER_OF_CLIP_PLANES 9

/* one bit for each clip plane a point is outside of */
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
	float xmin;
	float xmax;
	float ymin;
	float ymax;
	float zmin;
	float zmax;
} OBJECT_3D_BOUNDS;

typedef struct
{
	char unknown_0[0xc];
	float radius;
	OBJECT_3D_BOUNDS bounds;
} OBJECT_3D_GEOMETRY;

typedef struct
{
	unsigned int unknown : 16;
	unsigned int number : 16;
} GEOMETRY_ID;

/* known members only */
typedef struct
{
	union
	{
		int id;
		GEOMETRY_ID bits;
	} geometry;
	short shadow_geometry;
	char unknown_6[0xb];
	unsigned char number_of_sub_objects;
	char unknown_12[5];
	unsigned char unknown_17_0 : 7;
	unsigned char use_last_sub_object : 1;
	char unknown_18[0x30];
	float radius;
	char unknown_4c[0xc];
	int *sub_objects;
} OBJECT_3D_ENTRY;

typedef struct
{
	int unknown_0;
	int id;
	char unknown_8[8];
	VIEWPOINT vp;
	VECTOR view_position;
} OBJECT_3D_INSTANCE;

extern float data_5b2d24;

extern void func_42c330(MATRIX4 *result, VIEWPOINT *viewpoint);
extern void func_42c440(VECTOR *result, MATRIX4 *matrix, VECTOR *vector);
extern void func_42c710(MATRIX4 *result, MATRIX4 *a, MATRIX4 *b);
extern void func_42ce20(float angle, float *s, float *c);
extern OBJECT_3D_ENTRY *func_4386b0(int id);
extern OBJECT_3D_GEOMETRY *func_4386f0(int id);

int get_3d_visibility_sphere(VECTOR *position, float radius);

CLIP_PLANE visibility_clip_planes[NUMBER_OF_CLIP_PLANES];
MATRIX4 visibility_view_vp;

// FUNCTION: 0x43ebc0
void set_object_3d_instance_relative_position(OBJECT_3D_INSTANCE *obj)
{
	VECTOR relative;
	float x;
	float y;
	float z;

	relative.x = obj->vp.position.x - visual_3d_vp->position.x;
	relative.y = obj->vp.position.y - visual_3d_vp->position.y;
	relative.z = obj->vp.position.z - visual_3d_vp->position.z;
	relative.w = obj->vp.position.w - visual_3d_vp->position.w;
	x = vector_xyz_dot_product_function(&relative, &visual_3d_vp->xv);
	y = vector_xyz_dot_product_function(&relative, &visual_3d_vp->yv);
	z = vector_xyz_dot_product_function(&relative, &visual_3d_vp->zv);
	obj->view_position.x = x;
	obj->view_position.y = y;
	obj->view_position.z = z;
	obj->view_position.w = 0.0f;
}

// FUNCTION: 0x43ec50
void get_position_3d_relative_position(VECTOR *position, VECTOR *r)
{
	VECTOR relative;
	float x;
	float y;
	float z;

	relative.x = position->x - visual_3d_vp->position.x;
	relative.y = position->y - visual_3d_vp->position.y;
	relative.z = position->z - visual_3d_vp->position.z;
	relative.w = position->w - visual_3d_vp->position.w;
	x = vector_xyz_dot_product_function(&relative, &visual_3d_vp->xv);
	y = vector_xyz_dot_product_function(&relative, &visual_3d_vp->yv);
	z = vector_xyz_dot_product_function(&relative, &visual_3d_vp->zv);
	r->x = x;
	r->y = y;
	r->z = z;
	r->w = 0.0f;
}

// FUNCTION: 0x43ece0
VECTOR get_position_3d_view_position(VECTOR position)
{
	VECTOR relative;

	relative.x = position.x - visual_3d_vp->position.x;
	relative.y = position.y - visual_3d_vp->position.y;
	relative.z = position.z - visual_3d_vp->position.z;
	relative.w = 0.0f;
	func_42c440(&relative, &visibility_view_vp, &relative);
	return relative;
}

// FUNCTION: 0x43ed40
OBJECT_3D_VISIBILITY get_object_3d_instance_visibility(OBJECT_3D_INSTANCE *obj)
{
	float radius = func_4386b0(obj->id)->radius;

	if (get_3d_visibility_sphere(&obj->view_position, radius))
		return OBJECT_3D_COMPLETELY_VISIBLE;
	return OBJECT_3D_NOT_VISIBLE;
}

// FUNCTION: 0x43ed70
int get_object_3d_outcode(OBJECT_3D_GEOMETRY *geometry, VIEWPOINT *vp, VECTOR *pos, int *outcode)
{
	float x_distance;
	float plane_x;
	int bound_count;
	int object_outcode;
	VECTOR rel;
	MATRIX4 combined_viewing_matrix;
	VECTOR box[8];
	int object_outcode2;
	MATRIX4 object_matrix;
	float value;
	float y_distance;
	int should_check_bounding_box;
	float plane_y;
	int this_outcode;

	plane_x = pos->x * visibility_clip_planes[0].x;
	should_check_bounding_box = 0;
	x_distance = -pos->z * visibility_clip_planes[0].z + geometry->radius;
	if (plane_x < x_distance || -plane_x < x_distance)
		should_check_bounding_box = 1;
	plane_y = pos->y * visibility_clip_planes[2].y;
	y_distance = -pos->z * visibility_clip_planes[2].z + geometry->radius;
	if (plane_y < y_distance || -plane_y < y_distance)
		should_check_bounding_box = 1;
	if (pos->z * visibility_clip_planes[4].z < visibility_clip_planes[4].d + geometry->radius)
		should_check_bounding_box = 1;
	if (!should_check_bounding_box)
	{
		*outcode = 0;
		return 0;
	}
	box[0].x = geometry->bounds.xmin;
	box[0].y = geometry->bounds.ymin;
	box[0].z = geometry->bounds.zmin;
	box[0].w = 1.0f;
	box[1].x = geometry->bounds.xmin;
	box[1].y = geometry->bounds.ymin;
	box[1].z = geometry->bounds.zmax;
	box[1].w = 1.0f;
	box[2].x = geometry->bounds.xmin;
	box[2].y = geometry->bounds.ymax;
	box[2].z = geometry->bounds.zmin;
	box[2].w = 1.0f;
	box[3].x = geometry->bounds.xmin;
	box[3].y = geometry->bounds.ymax;
	box[3].z = geometry->bounds.zmax;
	box[3].w = 1.0f;
	box[4].x = geometry->bounds.xmax;
	box[4].y = geometry->bounds.ymin;
	box[4].z = geometry->bounds.zmin;
	box[4].w = 1.0f;
	box[5].x = geometry->bounds.xmax;
	box[5].y = geometry->bounds.ymin;
	box[5].z = geometry->bounds.zmax;
	box[5].w = 1.0f;
	box[6].x = geometry->bounds.xmax;
	box[6].y = geometry->bounds.ymax;
	box[6].z = geometry->bounds.zmin;
	box[6].w = 1.0f;
	box[7].x = geometry->bounds.xmax;
	box[7].y = geometry->bounds.ymax;
	box[7].z = geometry->bounds.zmax;
	box[7].w = 1.0f;
	object_matrix.m[0][0] = vp->xv.x;
	object_matrix.m[0][1] = vp->xv.y;
	object_matrix.m[0][2] = vp->xv.z;
	object_matrix.m[0][3] = vp->xv.w;
	object_matrix.m[1][0] = vp->yv.x;
	object_matrix.m[1][1] = vp->yv.y;
	object_matrix.m[1][2] = vp->yv.z;
	object_matrix.m[1][3] = vp->yv.w;
	object_matrix.m[2][0] = vp->zv.x;
	object_matrix.m[2][1] = vp->zv.y;
	object_matrix.m[2][2] = vp->zv.z;
	object_outcode = CLIP_ALL;
	object_outcode2 = 0;
	object_matrix.m[0][3] = 0.0f;
	object_matrix.m[1][3] = 0.0f;
	object_matrix.m[2][3] = 0.0f;
	object_matrix.m[3][0] = 0.0f;
	object_matrix.m[3][1] = 0.0f;
	object_matrix.m[3][2] = 0.0f;
	object_matrix.m[3][3] = 0.0f;
	func_42c710(&combined_viewing_matrix, &object_matrix, &visibility_view_vp);
	combined_viewing_matrix.m[3][0] = pos->x;
	combined_viewing_matrix.m[3][1] = pos->y;
	combined_viewing_matrix.m[3][2] = pos->z;
	combined_viewing_matrix.m[3][3] = 1.0f;
	for (bound_count = 0; bound_count < 8; bound_count++)
	{
		func_42c440(&rel, &combined_viewing_matrix, &box[bound_count]);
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

// FUNCTION: 0x43f0e0
OBJECT_3D_BOUNDS *get_object_3d_bounding_box(int scene_id)
{
	OBJECT_3D_ENTRY *scene = func_4386b0(scene_id);
	OBJECT_3D_GEOMETRY *geometry = NULL;

	if (scene->geometry.bits.number)
	{
		geometry = func_4386f0(scene->geometry.id);
		return &geometry->bounds;
	}
	if (scene->use_last_sub_object)
	{
		geometry = func_4386f0(scene->sub_objects[0]);
		if (!geometry)
			geometry = func_4386f0(scene->sub_objects[scene->number_of_sub_objects - 1]);
	}
	else if (scene->number_of_sub_objects)
		geometry = func_4386f0(scene->sub_objects[0]);
	if (geometry)
		return &geometry->bounds;
	return NULL;
}

// FUNCTION: 0x43f150
float get_object_3d_radius(int scene_id)
{
	return func_4386b0(scene_id)->radius;
}

// FUNCTION: 0x43f160
OBJECT_3D_BOUNDS *get_object_3d_shadow_bounding_box(int scene_id)
{
	OBJECT_3D_ENTRY *scene = func_4386b0(scene_id);
	GEOMETRY_ID id;

	if (!scene->shadow_geometry)
		return NULL;
	*(int *)&id = scene_id;
	id.number = scene->shadow_geometry;
	return &func_4386f0(*(int *)&id)->bounds;
}

// FUNCTION: 0x43f1a0
void initialise_3d_visibility_viewcone(void)
{
	float width_view_angle = active_3d_environment->width_view_angle;
	float height_view_angle = active_3d_environment->height_view_angle;
	float sin_width;
	float cos_width;
	float sin_height;
	float cos_height;

	width_view_angle += width_view_angle / (active_3d_environment->xmax - active_3d_environment->xmin) * 2.0f;
	height_view_angle += height_view_angle / (active_3d_environment->ymax - active_3d_environment->ymin) * 2.0f;
	func_42ce20(width_view_angle * 0.5f, &sin_width, &cos_width);
	func_42ce20(height_view_angle * 0.5f, &sin_height, &cos_height);
	visibility_clip_planes[0].x = cos_width;
	visibility_clip_planes[0].y = 0.0f;
	visibility_clip_planes[0].z = sin_width;
	visibility_clip_planes[0].d = 0.0f;
	visibility_clip_planes[1].x = -cos_width;
	visibility_clip_planes[1].y = 0.0f;
	visibility_clip_planes[1].z = sin_width;
	visibility_clip_planes[1].d = 0.0f;
	visibility_clip_planes[2].x = 0.0f;
	visibility_clip_planes[2].y = -cos_height;
	visibility_clip_planes[2].z = sin_height;
	visibility_clip_planes[2].d = 0.0f;
	visibility_clip_planes[3].x = 0.0f;
	visibility_clip_planes[3].y = cos_height;
	visibility_clip_planes[3].z = sin_height;
	visibility_clip_planes[3].d = 0.0f;
	visibility_clip_planes[4].x = 0.0f;
	visibility_clip_planes[4].y = 0.0f;
	visibility_clip_planes[4].z = 1.0f;
	visibility_clip_planes[4].d = data_5b2d24;
	func_42c330(&visibility_view_vp, visual_3d_vp);
	visibility_view_vp.m[0][3] = 0.0f;
	visibility_view_vp.m[1][3] = 0.0f;
	visibility_view_vp.m[2][3] = 0.0f;
	visibility_view_vp.m[3][0] = 0.0f;
	visibility_view_vp.m[3][1] = 0.0f;
	visibility_view_vp.m[3][2] = 0.0f;
	visibility_view_vp.m[3][3] = 0.0f;
}

// FUNCTION: 0x43f310
int get_3d_visibility_sphere(VECTOR *position, float radius)
{
	if (-radius > position->z)
		return 0;
	if ((float)fabs(position->x) * visibility_clip_planes[0].x - position->z * visibility_clip_planes[0].z > radius)
		return 0;
	if ((float)fabs(position->y) * -visibility_clip_planes[2].y - position->z * visibility_clip_planes[2].z > radius)
		return 0;
	return 1;
}

// FUNCTION: 0x43f380
int is_3d_sphere_visible(VECTOR position, float radius)
{
	float x = (float)fabs(position.x);
	float y = (float)fabs(position.y);
	float z = position.z;
	float distance;
	int outside;

	if (z + radius < 0.0f)
		return 0;
	distance = radius - (x * visibility_clip_planes[0].x - z * visibility_clip_planes[0].z);
	outside = *(int *)&distance;
	distance = radius - (y * -visibility_clip_planes[2].y - z * visibility_clip_planes[2].z);
	outside |= *(int *)&distance;
	if (outside & 0x80000000)
		return 0;
	return 1;
}
