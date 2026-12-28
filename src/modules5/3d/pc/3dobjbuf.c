/* \modules5\3d\pc\3dobjbuf.c: the 3d objects of a scene, put into its render list and drawn from it. Names are FR2's and TIR's;
   insert_object_into_3d_scene_unclipped, insert_nonzbuffered_scene_slot_into_3d_scene and set_billboard_viewpoint are ours. Original range 0x43f830-0x4400ba. */

#include <math.h>
#include <stddef.h>
#include <3denvset.h>
#include <3drelist.h>
#include <3dview.h>
#include <debug.h>
#include <vector.h>
#include <lines3d.h>
#include <matrix.h>
#include <d3dwrap.h>
#include <d3dinfo.h>

/* the types of the scene slots */
#define SCENE_SLOT_OBJECT 1
#define SCENE_SLOT_TRANSPARENT_OBJECT 4

/* below this an object can't be seen at all */
#define MINIMUM_TRANSPARENCY 12

/* known members only */
typedef struct
{
	int unknown_0;
	int id;
	int unknown_8;
	float distance;
	VIEWPOINT vp;
	VECTOR view_position;
	char unknown_60[0x10];
	unsigned int unknown_70_0 : 1;
	unsigned int inside_out : 1;
	unsigned int data_74_valid : 1;
	unsigned int unknown_70_3 : 1;
	unsigned int transparent : 1;
	unsigned int billboard : 1;
	unsigned int unknown_70_6 : 10;
	unsigned int transparency : 8;
	unsigned int unknown_70_24 : 8;
	int data_74;
} OBJECT_3D_INSTANCE;

/* known members only */
typedef struct
{
	char unknown_0[0x48];
	float radius;
	float maximum_distance;
} OBJECT_3D_ENTRY;

extern int scene_mirrored;

extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_lines_drawn_last(int a);
extern void set_d3d_render_state(int a, int b);
extern OBJECT_3D_ENTRY *get_object_3d_scene_ptr(int id);
extern void set_object_3d_texture_livery(OBJECT_3D_INSTANCE *object);
extern void set_object_3d_instance_relative_position(OBJECT_3D_INSTANCE *obj);
extern int get_3d_visibility_sphere(VECTOR *position, float radius);
extern void draw_3d_object(OBJECT_3D_INSTANCE *object, float distance);
extern void draw_translucent_objects(void *data, OBJECT_3D_INSTANCE *object, float distance);
extern void set_object_3d_instance_lights(int a);
extern void reset_object_3d_lights(void);
extern void set_object_3d_projection_matrices(int system);
extern void set_object_3d_cull_mode(int mode);
extern void set_object_3d_culling_reversed(int a);
extern void initialise_geometry_buffers(void);
extern void draw_geometry_buffers(void);
extern void draw_translucent_geometry_buffers(void);
extern void draw_translucent_surfaces(void);

void insert_zbuffered_scene_slot_into_3d_scene(SCENE_SLOT_DRAWING_LIST *object);
void draw_3d_translucent_scene(void);
void draw_orthographic_3d_translucent_scene(void);
void draw_normal_scene_objects(SCENE_SLOT_DRAWING_LIST *object_order);
void draw_transparent_scene_objects(SCENE_SLOT_DRAWING_LIST *object_order);

int orthographic_scene = 0;
int object_3d_unread_flag_c = 1; /* nothing reads it; in 3ddraw.c or 3dobject.c it would move their _BSS */
VIEWPOINT billboard_viewpoint;
int last_number_of_objects_drawn;
int current_number_of_objects_drawn;

// FUNCTION: 0x43f830
int insert_object_into_3d_scene(OBJECT_3D_INSTANCE *object)
{
	OBJECT_3D_ENTRY *entry;
	SCENE_SLOT_DRAWING_LIST *slot;
	float factor;
	float distance;

	if (object->transparent && object->transparency < MINIMUM_TRANSPARENCY)
		return 0;
	if (object->billboard)
	{
		object->vp.xv.x = billboard_viewpoint.xv.x;
		object->vp.xv.y = billboard_viewpoint.xv.y;
		object->vp.xv.z = billboard_viewpoint.xv.z;
		object->vp.xv.w = billboard_viewpoint.xv.w;
		object->vp.yv.x = billboard_viewpoint.yv.x;
		object->vp.yv.y = billboard_viewpoint.yv.y;
		object->vp.yv.z = billboard_viewpoint.yv.z;
		object->vp.yv.w = billboard_viewpoint.yv.w;
		object->vp.zv.x = billboard_viewpoint.zv.x;
		object->vp.zv.y = billboard_viewpoint.zv.y;
		object->vp.zv.z = billboard_viewpoint.zv.z;
		object->vp.zv.w = billboard_viewpoint.zv.w;
	}
	set_object_3d_instance_relative_position(object);
	entry = get_object_3d_scene_ptr(object->id);
	if (active_3d_environment)
		factor = active_3d_environment->approximation_factor;
	else
		factor = 1.0f;
	distance = vector_xyz_magnitude(&object->view_position);
	object->distance = distance;
	if (distance * factor > entry->maximum_distance)
		return 0;
	if (get_3d_visibility_sphere(&object->view_position, entry->radius))
	{
		slot = get_3d_scene_slot();
		if (slot)
		{
			slot->type = SCENE_SLOT_OBJECT;
			slot->z = distance;
			slot->object = object;
			insert_zbuffered_scene_slot_into_3d_scene(slot);
			return 1;
		}
	}
	return 0;
}

// FUNCTION: 0x43f970
int insert_object_into_3d_scene_unclipped(OBJECT_3D_INSTANCE *object)
{
	SCENE_SLOT_DRAWING_LIST *slot;

	set_object_3d_instance_relative_position(object);
	slot = get_3d_scene_slot();
	if (!slot)
		return 0;
	slot->type = SCENE_SLOT_OBJECT;
	slot->z = object->view_position.z;
	slot->object = object;
	insert_zbuffered_scene_slot_into_3d_scene(slot);
	return 1;
}

// FUNCTION: 0x43f9b0
void insert_zbuffered_scene_slot_into_3d_scene(SCENE_SLOT_DRAWING_LIST *object)
{
	object->pred = NULL;
	object->succ = current_3d_render_list->zbuffered_list;
	if (current_3d_render_list->zbuffered_list)
		current_3d_render_list->zbuffered_list->pred = object;
	current_3d_render_list->zbuffered_list = object;
}

// FUNCTION: 0x43f9e0
void insert_nonzbuffered_scene_slot_into_3d_scene(SCENE_SLOT_DRAWING_LIST *object)
{
	if (!current_3d_render_list->last_nonzbuffered_insert_point)
	{
		current_3d_render_list->nonzbuffered_sorted_list = object;
		current_3d_render_list->nonzbuffered_sorted_list->pred = NULL;
		current_3d_render_list->nonzbuffered_sorted_list->succ = NULL;
		current_3d_render_list->last_nonzbuffered_insert_point = current_3d_render_list->nonzbuffered_sorted_list;
	}
	else if (object->z < current_3d_render_list->last_nonzbuffered_insert_point->z)
	{
		while (current_3d_render_list->last_nonzbuffered_insert_point)
		{
			if (object->z >= current_3d_render_list->last_nonzbuffered_insert_point->z)
			{
				object->pred = current_3d_render_list->last_nonzbuffered_insert_point->pred;
				object->succ = current_3d_render_list->last_nonzbuffered_insert_point;
				current_3d_render_list->last_nonzbuffered_insert_point->pred = object;
				if (object->pred)
					object->pred->succ = object;
				current_3d_render_list->last_nonzbuffered_insert_point = object;
				return;
			}
			else if (current_3d_render_list->last_nonzbuffered_insert_point->succ)
				current_3d_render_list->last_nonzbuffered_insert_point = current_3d_render_list->last_nonzbuffered_insert_point->succ;
			else
			{
				current_3d_render_list->last_nonzbuffered_insert_point->succ = object;
				object->pred = current_3d_render_list->last_nonzbuffered_insert_point;
				object->succ = NULL;
				current_3d_render_list->last_nonzbuffered_insert_point = object;
				return;
			}
		}
	}
	else
	{
		while (current_3d_render_list->last_nonzbuffered_insert_point)
		{
			if (object->z <= current_3d_render_list->last_nonzbuffered_insert_point->z)
			{
				object->pred = current_3d_render_list->last_nonzbuffered_insert_point;
				object->succ = current_3d_render_list->last_nonzbuffered_insert_point->succ;
				current_3d_render_list->last_nonzbuffered_insert_point->succ = object;
				if (object->succ)
					object->succ->pred = object;
				current_3d_render_list->last_nonzbuffered_insert_point = object;
				return;
			}
			else if (current_3d_render_list->last_nonzbuffered_insert_point->pred)
				current_3d_render_list->last_nonzbuffered_insert_point = current_3d_render_list->last_nonzbuffered_insert_point->pred;
			else
			{
				current_3d_render_list->nonzbuffered_sorted_list->pred = object;
				object->succ = current_3d_render_list->nonzbuffered_sorted_list;
				object->pred = NULL;
				current_3d_render_list->nonzbuffered_sorted_list = object;
				current_3d_render_list->last_nonzbuffered_insert_point = object;
				return;
			}
		}
	}
}

// FUNCTION: 0x43faf0
void draw_3d_scene(int draw_translucencies)
{
	orthographic_scene = 0;
	set_d3d_lines_drawn_last(0);
	if (draw_translucencies && current_3d_render_list->nonzbuffered_sorted_list)
	{
#line 324 "\modules5\3d\pc\3dobjbuf.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to draw translucencies - there already are some");
	}
	if (current_3d_render_list->zbuffered_list)
	{
		set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 1, 1);
		draw_normal_scene_objects(current_3d_render_list->zbuffered_list);
		current_3d_render_list->zbuffered_list = NULL;
	}
	render_3d_lines();
	if (draw_translucencies)
		draw_3d_translucent_scene();
}

// FUNCTION: 0x43fb90
void draw_3d_translucent_scene(void)
{
	if (current_3d_render_list->nonzbuffered_sorted_list)
	{
		set_d3d_alpha_fog_zbuffer(1, active_3d_environment->fogmode != 2, 1, 0);
		draw_transparent_scene_objects(current_3d_render_list->nonzbuffered_sorted_list);
		set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 1, 1);
		clear_3d_scene_nonzbuffered_objects();
	}
}

// FUNCTION: 0x43fc00
void draw_orthographic_3d_scene(int draw_translucencies)
{
	orthographic_scene = 1;
	set_d3d_lines_drawn_last(0);
	set_object_3d_projection_matrices(0);
	if (draw_translucencies && current_3d_render_list->nonzbuffered_sorted_list)
	{
#line 387 "\modules5\3d\pc\3dobjbuf.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to draw translucencies - there already are some");
	}
	if (current_3d_render_list->zbuffered_list)
	{
		set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 1, 1);
		draw_normal_scene_objects(current_3d_render_list->zbuffered_list);
		current_3d_render_list->zbuffered_list = NULL;
	}
	if (draw_translucencies)
		draw_orthographic_3d_translucent_scene();
	orthographic_scene = 0;
}

// FUNCTION: 0x43fcc0
void draw_orthographic_3d_translucent_scene(void)
{
	orthographic_scene = 1;
	set_d3d_lines_drawn_last(0);
	set_object_3d_projection_matrices(0);
	if (current_3d_render_list->nonzbuffered_sorted_list)
	{
		set_d3d_alpha_fog_zbuffer(1, active_3d_environment->fogmode != 2, 1, 0);
		draw_transparent_scene_objects(current_3d_render_list->nonzbuffered_sorted_list);
		set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 1, 1);
		current_3d_render_list->nonzbuffered_sorted_list = NULL;
	}
	orthographic_scene = 0;
}

// FUNCTION: 0x43fd60
void draw_normal_scene_objects(SCENE_SLOT_DRAWING_LIST *object_order)
{
	SCENE_SLOT_DRAWING_LIST *transparent_objects;
	SCENE_SLOT_DRAWING_LIST *succ;

	initialise_geometry_buffers();
	transparent_objects = NULL;
	while (object_order)
	{
		succ = object_order->succ;
		switch (object_order->type)
		{
			case SCENE_SLOT_OBJECT:
				if (((OBJECT_3D_INSTANCE *)object_order->object)->transparent)
					transparent_objects = insert_zsorted_scene_slot_into_list(transparent_objects, object_order);
				else
				{
					set_object_3d_texture_livery(object_order->object);
					set_d3d_render_state(0x88, 1);
					if (((OBJECT_3D_INSTANCE *)object_order->object)->data_74_valid)
						set_object_3d_instance_lights(((OBJECT_3D_INSTANCE *)object_order->object)->data_74);
					if (((OBJECT_3D_INSTANCE *)object_order->object)->inside_out)
					{
						if (scene_mirrored)
							set_object_3d_cull_mode(3);
						else
							set_object_3d_cull_mode(2);
						set_object_3d_culling_reversed(1);
					}
					draw_3d_object(object_order->object, object_order->z);
					if (((OBJECT_3D_INSTANCE *)object_order->object)->inside_out)
					{
						draw_geometry_buffers();
						draw_translucent_surfaces();
						draw_translucent_geometry_buffers();
					}
					if (scene_mirrored)
						set_object_3d_cull_mode(2);
					else
						set_object_3d_cull_mode(3);
					set_object_3d_culling_reversed(1);
					if (((OBJECT_3D_INSTANCE *)object_order->object)->data_74_valid)
						reset_object_3d_lights();
					add_scene_slot_to_free_list(object_order);
				}
				break;

			default:
#line 536 "\modules5\3d\pc\3dobjbuf.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown object type in draw_3d_objects");
				break;
		}
		object_order = succ;
	}
	draw_geometry_buffers();
	draw_translucent_surfaces();
	draw_translucent_geometry_buffers();
	object_order = transparent_objects;
	while (object_order)
	{
		initialise_geometry_buffers();
		set_object_3d_texture_livery(object_order->object);
		set_d3d_render_state(0x88, 1);
		if (((OBJECT_3D_INSTANCE *)object_order->object)->data_74_valid)
			set_object_3d_instance_lights(((OBJECT_3D_INSTANCE *)object_order->object)->data_74);
		if (((OBJECT_3D_INSTANCE *)object_order->object)->inside_out)
		{
			if (scene_mirrored)
				set_object_3d_cull_mode(3);
			else
				set_object_3d_cull_mode(2);
		}
		set_object_3d_culling_reversed(1);
		draw_3d_object(object_order->object, object_order->z);
		draw_geometry_buffers();
		draw_translucent_surfaces();
		draw_translucent_geometry_buffers();
		if (scene_mirrored)
			set_object_3d_cull_mode(2);
		else
			set_object_3d_cull_mode(3);
		set_object_3d_culling_reversed(1);
		if (((OBJECT_3D_INSTANCE *)object_order->object)->data_74_valid)
			reset_object_3d_lights();
		succ = object_order->succ;
		add_scene_slot_to_free_list(object_order);
		object_order = succ;
	}
	if (d3d.mixed_vertex_processing)
		set_d3d_software_vertex_processing(0);
}

// FUNCTION: 0x43ff80
void draw_transparent_scene_objects(SCENE_SLOT_DRAWING_LIST *object_order)
{
	while (object_order)
	{
		SCENE_SLOT_DRAWING_LIST *succ;

		switch (object_order->type)
		{
			case SCENE_SLOT_TRANSPARENT_OBJECT:
				set_object_3d_texture_livery(object_order->instance);
				if (object_order->inside_out)
				{
					if (scene_mirrored)
						set_object_3d_cull_mode(3);
					else
						set_object_3d_cull_mode(2);
				}
				set_object_3d_culling_reversed(1);
				set_d3d_render_state(0x88, 1);
				set_d3d_render_state(0x89, 1);
				draw_translucent_objects(object_order->object, object_order->instance, object_order->z);
				if (scene_mirrored)
					set_object_3d_cull_mode(2);
				else
					set_object_3d_cull_mode(3);
				set_object_3d_culling_reversed(1);
				break;

			default:
#line 685 "\modules5\3d\pc\3dobjbuf.c"
				set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown object type in draw_3d_objects");
				break;
		}
		succ = object_order->succ;
		add_scene_slot_to_free_list(object_order);
		object_order = succ;
	}
	if (d3d.mixed_vertex_processing)
		set_d3d_software_vertex_processing(0);
}

// FUNCTION: 0x440070
void set_billboard_viewpoint(void)
{
	VIEWPOINT vp;

	get_3d_transformation_matrix(&vp, 0.0f, 0.0f, -(float)atan2(-visual_3d_vp->xv.y, visual_3d_vp->yv.y));
	multiply_4d_matrix_matrix(&billboard_viewpoint, &vp, visual_3d_vp);
}
