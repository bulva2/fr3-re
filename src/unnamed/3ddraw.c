/* Object 121 (file name unknown): draws a 3d object: its geometry or its hierarchy of sub objects, the solid surfaces at once and the
   translucent ones through a list that is drawn in depth order later. draw_3d_object and draw_sub_object are FR2's names, the others
   ours. Original range 0x4400c0-0x440ebd. */

#include <stddef.h>
#include <math.h>
#include <string.h>
#include <3drelist.h>
#include <3dview.h>
#include <obj3d.h>
#include <matrix.h>

#define MAXIMUM_TRANSLUCENT_OBJECTS 1024

/* known members only */
typedef struct
{
	unsigned short flags;
	unsigned short texture;
} OBJECT_3D_SURFACE;

typedef struct
{
	char unknown_0[0x28];
	unsigned short number_of_surfaces;
	unsigned char lit : 1;
	unsigned char unknown_2a_1 : 7;
	unsigned short *indices;
	OBJECT_3D_SURFACE *surfaces;
	float *points;
	unsigned short number_of_translucent_surfaces;
} OBJECT_3D_GEOMETRY;

/* a part of a scene, as loaded */
typedef struct SUB_OBJECT_DATA
{
	object_3d_id_number geometry_id;
	unsigned char number_of_sub_objects;
	unsigned char number_of_named_sub_objects : 6;
	unsigned char visible : 1;
	unsigned char unknown_5_7 : 1;
	unsigned char named : 1;
	unsigned char unknown_6_1 : 7;
	unsigned char billboard : 1;
	unsigned char unknown_7_1 : 7;
	int unknown_8;
	float x;
	float y;
	float z;
	float heading;
	float pitch;
	float roll;
	int unknown_24;
	struct SUB_OBJECT_DATA *sub_objects;
} SUB_OBJECT_DATA;

typedef struct
{
	object_3d_id_number geometry_id;
	char unknown_4[0xd];
	unsigned char number_of_approximations;
	unsigned char number_of_lod_thresholds;
	char unknown_13[4];
	unsigned char unknown_17_0 : 7;
	unsigned char no_hierarchy : 1;
	char unknown_18[0x34];
	float fade_distance;
	char unknown_50[8];
	union
	{
		SUB_OBJECT_DATA *sub_objects;
		object_3d_id_number *geometry_ids;
	} hierarchy;
} OBJECT_3D_SCENE;

/* a part of an instance; one without a name ends after the flags */
typedef struct
{
	void *parent;
	char *sub_objects;
	unsigned int visible : 1;
	unsigned int unknown_8_1 : 3;
	unsigned int billboard : 1;
	unsigned int unknown_8_5 : 27;
	int unknown_c;
} OBJECT_3D_UNNAMED_SUB_INSTANCE;

typedef struct
{
	void *parent;
	char *sub_objects;
	unsigned int visible : 1;
	unsigned int unknown_8_1 : 3;
	unsigned int billboard : 1;
	unsigned int unknown_8_5 : 27;
	int unknown_c;
	VECTOR position;
	float heading;
	float pitch;
	float roll;
	float unknown_2c;
} OBJECT_3D_SUB_INSTANCE;

typedef struct
{
	void *parent;
	object_3d_id_number scene_id;
	object_3d_id_number livery_id;
	int unknown_c;
	VIEWPOINT vp;
	VECTOR view_position;
	VECTOR scale;
	unsigned int visible : 1;
	unsigned int inside_out : 1;
	unsigned int lit : 1;
	unsigned int environment_lit : 1;
	unsigned int translucent : 1;
	unsigned int billboard : 1;
	unsigned int fades : 1;
	unsigned int unknown_70_7 : 1;
	unsigned int unknown_70_8 : 1;
	unsigned int fixed_approximation : 1;
	unsigned int approximation : 6;
	unsigned int translucency : 8;
	unsigned int unknown_70_24 : 8;
	void *light;
	char *sub_objects;
} OBJECT_3D_INSTANCE;

/* an object with translucent surfaces that waits for being drawn */
typedef struct TRANSLUCENT_OBJECT
{
	VIEWPOINT vp;
	VECTOR position;
	object_3d_id_number geometry_id;
	VECTOR scale;
	unsigned int clipped : 1;
	unsigned int unknown_64_1 : 31;
	float unknown_68;
	void *light;
	struct TRANSLUCENT_OBJECT *succ;
} TRANSLUCENT_OBJECT;

/* an object whose solid surfaces are drawn sorted by texture; known members only */
typedef struct
{
	VIEWPOINT world;
	VECTOR light_direction;
	VECTOR light_colour;
	VECTOR ambient;
	char unknown_70[0x14];
	float unknown_84;
	float translucency;
	int unknown_8c;
	OBJECT_3D_INSTANCE *object;
} SOLID_OBJECT;

extern int orthographic_scene;
extern VIEWPOINT billboard_viewpoint;
extern VIEWPOINT data_79d2b0;
extern int data_79d2f0;
extern int data_79d2f8;
extern float data_79d2fc;
extern TRANSLUCENT_OBJECT data_79d380[];
extern VIEWPOINT data_7ba380;
extern VECTOR data_7ba3c0;
extern object_3d_id_number data_7ba3d0;
extern VIEWPOINT *data_7ba3d4;
extern VECTOR data_7ba404;
extern VECTOR data_7ba424;
extern VECTOR data_7ba434;
extern int data_7ba47c;
extern OBJECT_3D_INSTANCE *data_7ba4a0;
extern VECTOR *data_7ba4b0;
extern float data_7ba4cc;
extern float data_7ba4d4;
extern TRANSLUCENT_OBJECT *data_7ba4e4;
extern OBJECT_3D_SURFACE *data_7ba4ec;

extern void set_d3d_render_state_without_flush(int state, int value);
extern void set_d3d_texture_stage_state_without_flush(int stage, int state, int value);
extern int get_scene_approximation_number(OBJECT_3D_SCENE *scene, float distance);
extern void *get_object_3d_database(object_3d_id_number id);
extern OBJECT_3D_SCENE *get_object_3d_scene_ptr(object_3d_id_number id);
extern OBJECT_3D_GEOMETRY *get_object_3d_geometry_ptr(object_3d_id_number id);
extern int get_object_3d_outcode(OBJECT_3D_GEOMETRY *geometry, VIEWPOINT *vp, VECTOR *position, int *outcode);
extern void insert_nonzbuffered_scene_slot_into_3d_scene(SCENE_SLOT_DRAWING_LIST *object);
extern OBJECT_3D_SURFACE *func_440ec0(OBJECT_3D_SURFACE *surface);
extern void func_441290(VIEWPOINT *vp, VIEWPOINT *view, VECTOR *scale, VECTOR *position);
extern void func_4413d0(void *light);
extern void func_441400(void);
extern void func_441ea0(int flag);
extern SOLID_OBJECT *add_geometry_slot(void *db, OBJECT_3D_GEOMETRY *geometry, int outcode);
extern void add_geometry_slot_surfaces(SOLID_OBJECT *solid_object);
extern void add_geometry_slot_translucent_surfaces(SOLID_OBJECT *solid_object);
extern void add_translucent_surface(VIEWPOINT *vp, object_3d_id_number geometry_id, void *light, SOLID_OBJECT *solid_object);
extern void draw_geometry_object(TRANSLUCENT_OBJECT *object, VIEWPOINT *vp, OBJECT_3D_INSTANCE *instance);

void draw_sub_object(OBJECT_3D_SUB_INSTANCE *obj, SUB_OBJECT_DATA *scene, VIEWPOINT *parent_viewpoint, VECTOR *parent_position);
void add_translucent_object(int outcode);
void add_solid_object_surfaces(OBJECT_3D_GEOMETRY *geometry, SOLID_OBJECT *solid_object);

// FUNCTION: 0x4400c0
void draw_3d_object(OBJECT_3D_INSTANCE *obj, float eye_distance)
{
	int outcode;
	object_3d_id_number geometry_id;
	OBJECT_3D_SCENE *scene;
	OBJECT_3D_GEOMETRY *geometry;

	data_7ba4a0 = obj;
	memcpy(&data_79d2b0, &obj->vp, sizeof(VIEWPOINT));
	set_d3d_render_state_without_flush(9, 2);
	set_d3d_texture_stage_state_without_flush(0, 4, 4);
	set_d3d_texture_stage_state_without_flush(0, 5, 2);
	set_d3d_texture_stage_state_without_flush(0, 6, 0);
	set_d3d_render_state_without_flush(0xf, 1);
	set_d3d_render_state_without_flush(0x18, 0x7f);
	set_d3d_render_state_without_flush(0x19, 7);
	set_d3d_render_state_without_flush(0x91, 0);
	set_d3d_render_state_without_flush(0x93, 0);
	set_d3d_render_state_without_flush(0x92, 0);
	scene = get_object_3d_scene_ptr(obj->scene_id);
	data_7ba4b0 = &obj->view_position;
	data_7ba3c0.x = obj->scale.x;
	data_7ba3c0.y = obj->scale.y;
	data_7ba3c0.z = obj->scale.z;
	data_7ba3c0.w = obj->scale.w;
	data_79d2f0 = obj->billboard;
	func_441290(&obj->vp, visual_3d_vp, &data_7ba3c0, data_7ba4b0);
	data_79d2f8 = 0;
	data_79d2fc = 1.0f;
	if (obj->fades)
	{
		float factor = active_3d_environment ? (float)fabs(active_3d_environment->approximation_factor) : 1.0f;

		factor *= eye_distance;
		factor /= scene->fade_distance;
		if (factor >= 0.5f)
		{
			data_79d2f8 = 1;
			data_79d2fc = 1.0f;
		}
	}
	if (scene->no_hierarchy)
	{
		int approximation = obj->fixed_approximation ? obj->approximation : get_scene_approximation_number(scene, eye_distance);

		approximation = approximation > scene->number_of_approximations ? 0 : approximation;
		{
			int index = approximation * sizeof(object_3d_id_number);
			char *geometry_ids = (char *)scene->hierarchy.geometry_ids;

			geometry_ids += index;
			geometry_id = *(object_3d_id_number *)geometry_ids;
		}
	}
	else
		geometry_id = scene->geometry_id;
	geometry = get_object_3d_geometry_ptr(geometry_id);
	{
		VIEWPOINT *vp = &obj->vp;

		data_7ba3d4 = vp;
	}
	data_7ba3d0 = geometry_id;
	data_7ba4e4 = NULL;
	data_7ba4d4 = 1.0f;
	if (obj->translucent)
		data_7ba4d4 = obj->translucency / 255.0f;
	if (geometry)
	{
		if (orthographic_scene || !get_object_3d_outcode(geometry, &obj->vp, data_7ba4b0, &outcode))
		{
			data_7ba4cc = 1.0f;
			if (geometry->number_of_surfaces && !data_79d2f8)
			{
				void *db = get_object_3d_database(geometry_id);
				SOLID_OBJECT *solid_object = add_geometry_slot(db, geometry, outcode);

				if (solid_object)
				{
					solid_object->world.xv.x = obj->vp.xv.x;
					solid_object->world.xv.y = obj->vp.xv.y;
					solid_object->world.xv.z = obj->vp.xv.z;
					solid_object->world.xv.w = obj->vp.xv.w;
					solid_object->world.yv.x = obj->vp.yv.x;
					solid_object->world.yv.y = obj->vp.yv.y;
					solid_object->world.yv.z = obj->vp.yv.z;
					solid_object->world.yv.w = obj->vp.yv.w;
					solid_object->world.zv.x = obj->vp.zv.x;
					solid_object->world.zv.y = obj->vp.zv.y;
					solid_object->world.zv.z = obj->vp.zv.z;
					solid_object->world.zv.w = obj->vp.zv.w;
					solid_object->world.position.x = obj->vp.position.x - visual_3d_vp->position.x;
					solid_object->world.position.y = obj->vp.position.y - visual_3d_vp->position.y;
					solid_object->world.position.z = obj->vp.position.z - visual_3d_vp->position.z;
					solid_object->world.position.w = 1.0f;
					solid_object->unknown_84 = data_7ba4cc;
					solid_object->translucency = data_7ba4d4;
					solid_object->object = data_7ba4a0;
					add_solid_object_surfaces(geometry, solid_object);
					if (obj->environment_lit)
						add_translucent_surface(&obj->vp, geometry_id, obj->light, solid_object);
				}
			}
			if (data_79d2f8 || geometry->number_of_translucent_surfaces)
				add_translucent_object(outcode);
		}
	}
	if (!geometry && !scene->no_hierarchy)
	{
		if (scene->number_of_lod_thresholds)
		{
			int approximation = obj->fixed_approximation ? obj->approximation : get_scene_approximation_number(scene, eye_distance);

			if (obj->sub_objects)
			{
				OBJECT_3D_UNNAMED_SUB_INSTANCE *sub_object = (OBJECT_3D_UNNAMED_SUB_INSTANCE *)obj->sub_objects;
				SUB_OBJECT_DATA *sub_scene = &scene->hierarchy.sub_objects[approximation];

				draw_sub_object((OBJECT_3D_SUB_INSTANCE *)&sub_object[approximation], sub_scene, &obj->vp, data_7ba4b0);
			}
			else
			{
				SUB_OBJECT_DATA *sub_scene = scene->hierarchy.sub_objects;

				sub_scene += approximation;
				draw_sub_object(NULL, sub_scene, &obj->vp, data_7ba4b0);
			}
		}
		else if (scene->number_of_approximations)
		{
			if (obj->sub_objects)
			{
				char *sub_objects_ptr = obj->sub_objects;
				int count;

				for (count = 0; count < scene->number_of_approximations; count++)
				{
					SUB_OBJECT_DATA *sub_scene = &scene->hierarchy.sub_objects[count];

					if (sub_scene->named)
					{
						if (((OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr)->visible)
							draw_sub_object((OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr, sub_scene, &obj->vp, data_7ba4b0);
						sub_objects_ptr += sizeof(OBJECT_3D_SUB_INSTANCE);
					}
					else
					{
						if (sub_scene->visible)
							draw_sub_object((OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr, sub_scene, &obj->vp, data_7ba4b0);
						sub_objects_ptr += sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
					}
				}
			}
			else
			{
				int count;

				for (count = scene->number_of_approximations - 1; count >= 0; count--)
				{
					SUB_OBJECT_DATA *sub_scene = scene->hierarchy.sub_objects;

					sub_scene += count;
					if (sub_scene->visible)
						draw_sub_object(NULL, sub_scene, &obj->vp, data_7ba4b0);
				}
			}
		}
	}
	if (data_7ba4e4)
	{
		SCENE_SLOT_DRAWING_LIST *buffer = get_3d_scene_slot();

		if (buffer)
		{
			buffer->type = 4;
			buffer->z = eye_distance;
			buffer->object = data_7ba4e4;
			buffer->instance = obj;
			{
				int inside_out = obj->inside_out;

				buffer->inside_out = inside_out;
			}
			data_7ba4e4->light = NULL;
			if (obj->lit)
				data_7ba4e4->light = obj->light;
			insert_nonzbuffered_scene_slot_into_3d_scene(buffer);
		}
	}
}

// FUNCTION: 0x440650
void draw_sub_object(OBJECT_3D_SUB_INSTANCE *obj, SUB_OBJECT_DATA *scene, VIEWPOINT *parent_viewpoint, VECTOR *parent_position)
{
	VIEWPOINT rotation;
	VIEWPOINT vp;
	VECTOR position;
	OBJECT_3D_GEOMETRY *geometry;
	object_3d_id_number geometry_id;
	float heading;
	float roll;
	float pitch;
	VECTOR *previous_position;

	if (!obj || !scene->named)
	{
		position.x = scene->x;
		position.y = scene->y;
		position.z = scene->z;
		position.w = 1.0f;
		heading = scene->heading;
		pitch = scene->pitch;
		roll = scene->roll;
		data_7ba4cc = 1.0f;
	}
	else
	{
		position = obj->position;
		heading = obj->heading;
		pitch = obj->pitch;
		roll = obj->roll;
		data_7ba4cc = obj->unknown_2c;
	}
	geometry_id = scene->geometry_id;
	geometry = get_object_3d_geometry_ptr(geometry_id);
	multiply_4d_matrix_vector(&position, &data_7ba380, &position);
	previous_position = data_7ba4b0;
	data_7ba4b0 = &position;
	get_3d_transformation_matrix(&rotation, heading, -pitch, -roll);
	multiply_4d_matrix_matrix(&vp, &rotation, parent_viewpoint);
	if ((scene->named && obj && obj->billboard) || scene->billboard || data_79d2f0)
	{
		vp.xv.x = billboard_viewpoint.xv.x;
		vp.xv.y = billboard_viewpoint.xv.y;
		vp.xv.z = billboard_viewpoint.xv.z;
		vp.xv.w = billboard_viewpoint.xv.w;
		vp.yv.x = billboard_viewpoint.yv.x;
		vp.yv.y = billboard_viewpoint.yv.y;
		vp.yv.z = billboard_viewpoint.yv.z;
		vp.yv.w = billboard_viewpoint.yv.w;
		vp.zv.x = billboard_viewpoint.zv.x;
		vp.zv.y = billboard_viewpoint.zv.y;
		vp.zv.z = billboard_viewpoint.zv.z;
		vp.zv.w = billboard_viewpoint.zv.w;
	}
	copy_matrix(&rotation, &data_7ba380);
	func_441290(&vp, visual_3d_vp, &data_7ba3c0, data_7ba4b0);
	if (geometry)
	{
		int outcode;

		data_7ba3d0 = geometry_id;
		data_7ba3d4 = &vp;
		if (orthographic_scene || !get_object_3d_outcode(geometry, &vp, &position, &outcode))
		{
			if (geometry->number_of_surfaces && !data_79d2f8)
			{
				void *db = get_object_3d_database(geometry_id);
				SOLID_OBJECT *solid_object = add_geometry_slot(db, geometry, outcode);

				if (solid_object)
				{
					solid_object->world.xv.x = data_7ba3c0.x * vp.xv.x;
					solid_object->world.xv.y = data_7ba3c0.x * vp.xv.y;
					solid_object->world.xv.z = data_7ba3c0.x * vp.xv.z;
					solid_object->world.xv.w = 0.0f;
					solid_object->world.yv.x = data_7ba3c0.y * vp.yv.x;
					solid_object->world.yv.y = data_7ba3c0.y * vp.yv.y;
					solid_object->world.yv.z = data_7ba3c0.y * vp.yv.z;
					solid_object->world.yv.w = 0.0f;
					solid_object->world.zv.x = data_7ba3c0.z * vp.zv.x;
					solid_object->world.zv.y = data_7ba3c0.z * vp.zv.y;
					solid_object->world.zv.z = data_7ba3c0.z * vp.zv.z;
					solid_object->world.zv.w = 0.0f;
					multiply_4d_matrix_vector(&solid_object->world.position, visual_3d_vp, data_7ba4b0);
					solid_object->world.position.w = 1.0f;
					solid_object->unknown_84 = data_7ba4cc;
					solid_object->translucency = data_7ba4d4;
					solid_object->object = data_7ba4a0;
					add_solid_object_surfaces(geometry, solid_object);
				}
			}
			if (geometry->number_of_translucent_surfaces || data_79d2f8)
				add_translucent_object(outcode);
		}
	}
	if (scene->number_of_sub_objects)
	{
		if (obj && obj->sub_objects)
		{
			int count;
			char *sub_objects_ptr = obj->sub_objects;

			for (count = 0; count < scene->number_of_sub_objects; count++)
			{
				SUB_OBJECT_DATA *sub_scene = &scene->sub_objects[count];

				if (sub_scene->named)
				{
					if (((OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr)->visible)
						draw_sub_object((OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr, sub_scene, &vp, data_7ba4b0);
					sub_objects_ptr += sizeof(OBJECT_3D_SUB_INSTANCE);
				}
				else
				{
					if (sub_scene->visible)
						draw_sub_object((OBJECT_3D_SUB_INSTANCE *)sub_objects_ptr, sub_scene, &vp, data_7ba4b0);
					sub_objects_ptr += sizeof(OBJECT_3D_UNNAMED_SUB_INSTANCE);
				}
			}
		}
		else
		{
			int count;

			for (count = scene->number_of_sub_objects - 1; count >= 0; count--)
			{
				if (scene->sub_objects[count].visible)
					draw_sub_object(NULL, &scene->sub_objects[count], &vp, data_7ba4b0);
			}
		}
	}
	memcpy(&data_7ba380, &rotation, sizeof(VIEWPOINT));
	data_7ba4b0 = previous_position;
}

// FUNCTION: 0x440a90
void add_translucent_object(int outcode)
{
	if (data_7ba47c >= MAXIMUM_TRANSLUCENT_OBJECTS)
		return;
	memcpy(&data_79d380[data_7ba47c].vp, data_7ba3d4, sizeof(VIEWPOINT));
	data_79d380[data_7ba47c].position = *data_7ba4b0;
	data_79d380[data_7ba47c].scale = data_7ba3c0;
	data_79d380[data_7ba47c].geometry_id = data_7ba3d0;
	data_79d380[data_7ba47c].unknown_68 = data_7ba4cc;
	data_79d380[data_7ba47c].clipped = outcode != 0;
	data_79d380[data_7ba47c].succ = data_7ba4e4;
	data_7ba4e4 = &data_79d380[data_7ba47c];
	data_7ba47c++;
}

// FUNCTION: 0x440ba0
void add_solid_object_surfaces(OBJECT_3D_GEOMETRY *geometry, SOLID_OBJECT *solid_object)
{
	int count;

	data_7ba4ec = geometry->surfaces;
	if (geometry->lit)
	{
		for (count = geometry->number_of_surfaces; count > 0; count--)
		{
			OBJECT_3D_SURFACE *next_surface = func_440ec0(data_7ba4ec);

			add_geometry_slot_surfaces(solid_object);
			data_7ba4ec = next_surface;
		}
	}
	else
	{
		solid_object->light_direction = data_7ba434;
		solid_object->light_colour = data_7ba424;
		solid_object->ambient = data_7ba404;
		for (count = geometry->number_of_surfaces; count > 0; count--)
		{
			OBJECT_3D_SURFACE *next_surface = func_440ec0(data_7ba4ec);

			add_geometry_slot_translucent_surfaces(solid_object);
			data_7ba4ec = next_surface;
		}
	}
}

// FUNCTION: 0x440c40
void draw_translucent_objects(TRANSLUCENT_OBJECT *list, OBJECT_3D_INSTANCE *instance, float eye_distance)
{
	OBJECT_3D_SCENE *scene;
	TRANSLUCENT_OBJECT *object = list;

	set_d3d_render_state_without_flush(0xf, 0);
	set_d3d_render_state_without_flush(0x1b, 1);
	set_d3d_render_state_without_flush(0x88, list->clipped != 0);
	func_441ea0(!instance->unknown_70_7);
	if (list->light)
		func_4413d0(list->light);
	data_7ba4d4 = 1.0f;
	if (instance->translucent)
		data_7ba4d4 = instance->translucency / 255.0f;
	data_79d2f8 = 0;
	data_79d2fc = 1.0f;
	if (instance->fades)
	{
		float factor;
		float level;

		scene = get_object_3d_scene_ptr(instance->scene_id);
		factor = active_3d_environment ? (float)fabs(active_3d_environment->approximation_factor) : 1.0f;
		level = factor * eye_distance;
		level /= scene->fade_distance;
		if (level >= 0.5f)
		{
			data_79d2f8 = 1;
			data_79d2fc = 1.0f - (level < 0.0f ? 0.0f : level > 1.0f ? 1.0f : level);
			data_79d2fc *= 2.0;
		}
	}
	while (object)
	{
		VIEWPOINT vp;

		data_7ba4b0 = &object->position;
		data_7ba4cc = object->unknown_68;
		data_7ba3c0 = object->scale;
		func_441290(&object->vp, visual_3d_vp, &object->scale, data_7ba4b0);
		data_7ba3d0 = object->geometry_id;
		data_7ba3d4 = &object->vp;
		vp.xv.x = object->vp.xv.x * data_7ba3c0.x;
		vp.xv.y = object->vp.xv.y * data_7ba3c0.x;
		vp.xv.z = object->vp.xv.z * data_7ba3c0.x;
		vp.xv.w = 0.0f;
		vp.yv.x = object->vp.yv.x * data_7ba3c0.y;
		vp.yv.y = object->vp.yv.y * data_7ba3c0.y;
		vp.yv.z = object->vp.yv.z * data_7ba3c0.y;
		vp.yv.w = 0.0f;
		vp.zv.x = object->vp.zv.x * data_7ba3c0.z;
		vp.zv.y = object->vp.zv.y * data_7ba3c0.z;
		vp.zv.z = object->vp.zv.z * data_7ba3c0.z;
		vp.zv.w = 0.0f;
		multiply_3d_matrix_vector(&vp.position, visual_3d_vp, data_7ba4b0);
		vp.position.w = 1.0f;
		draw_geometry_object(object, &vp, instance);
		object = object->succ;
	}
	if (list->light)
		func_441400();
}
