/* \modules5\3d\pc\3dscene.c: starting and ending a frame of 3d rendering, the scene's shadow list and the
   render primitive system. Names from FR2's ../modules3/3d/3dscene.c; the globals and the functions it has
   no name for are ours. */

#include <string.h>
#include <3denvset.h>
#include <debug.h>
#include <vector.h>
#include <lines3d.h>
#include <matrix.h>
#include <d3dwrap.h>

typedef struct
{
	char data_0[0xd8];
} SCENE_SHADOW;

extern VIEWPOINT *visual_3d_vp;
extern int rendering_mode;
int render_system_object_interrupt_mode = 0;
int scene_mirrored = 0;
int perspective_projection = 1;
int scene_unread_value = 0;
extern int last_number_of_objects_drawn;
extern int current_number_of_objects_drawn;

extern void reset_sub_object_search_statistics(void);
extern void report_sub_object_search_statistics(void);
extern int begin_d3d_scene(void);
extern void end_d3d_scene(void);
extern void set_fog_render_states(void);
extern void begin_d3d_statistics(int flag);
extern void end_d3d_statistics(int flag);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void reset_clip_statistics(void);
extern void report_clip_statistics(void);
extern void reset_light_3d_sources_in_3d_scene(void);
extern void insert_main_3d_light_into_3d_scene(VECTOR4 *direction);
extern void initialise_3d_visibility_viewcone(void);
extern void reset_3d_object_instance_pool(void);
extern void set_object_3d_projection_matrices(int system);
extern void set_object_3d_cull_mode(int mode);
extern void set_billboard_viewpoint(void);
extern void clear_3d_scene_zbuffered_objects(void);

SCENE_SHADOW scene_shadows[64];
VIEWPOINT start_3d_vp;
int number_of_scene_shadows_used;

// FUNCTION: 0x43f4e0
int begin_rendering_system(void)
{
	int result;

	reset_sub_object_search_statistics();
	reset_3d_lines();
	result = begin_d3d_scene();
	if (result)
	{
		VIEWPOINT view;

		set_4d_identity_matrix(&view);
		view.position.x = -visual_3d_vp->position.x;
		view.position.y = -visual_3d_vp->position.y;
		view.position.z = -visual_3d_vp->position.z;
		view.position.w = 1.0f;
		set_d3d_world_matrix(&view);
		begin_d3d_statistics(1);
		reset_clip_statistics();
		reset_light_3d_sources_in_3d_scene();
		reset_scene_shadows();
		if (active_3d_environment)
		{
			setup_environment_lights_in_scene(active_3d_environment);
			initialise_3d_visibility_viewcone();
		}
		clear_3d_scene_zbuffered_objects();
		reset_3d_object_instance_pool();
		set_fog_render_states();
		current_number_of_objects_drawn = 0;
		if (active_3d_environment)
			set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 1, 1);
		else
			set_d3d_alpha_fog_zbuffer(0, 0, 1, 1);
		set_object_3d_projection_matrices(perspective_projection);
		if (visual_3d_vp)
				start_3d_vp = *visual_3d_vp;
		if (visual_3d_vp)
		{
			float dot;
			VECTOR normal;

			vector_xyz_cross_product_function(&normal, &visual_3d_vp->xv, &visual_3d_vp->zv);
			dot = vector_xyz_dot_product_function(&normal, &visual_3d_vp->yv);
			if (perspective_projection)
			{
				if (dot < -0.5)
				{
					scene_mirrored = 0;
					set_object_3d_cull_mode(3);
				}
				else if (dot > 0.5f)
				{
					scene_mirrored = 1;
					set_object_3d_cull_mode(2);
				}
				else
				{
	#line 172 "\modules5\3d\pc\3dscene.c"
					set_error_location(__FILE__, __LINE__, 0); error_printf("Invalid 3d viewport (dp = %.4f)", dot);
				}
			}
			/* -0.0f, not 0.0f: the original loads dot before the zero (fld; fldz; fcompp). */
		else if (dot < -0.0f)
			{
				scene_mirrored = 0;
				set_object_3d_cull_mode(3);
			}
			else
			{
				scene_mirrored = 1;
				set_object_3d_cull_mode(2);
			}
			set_billboard_viewpoint();
		}
		rendering_mode = 2;
	}
	return result;
}

// FUNCTION: 0x43f6d0
void end_rendering_system(void)
{
	end_d3d_scene();
	end_d3d_statistics(1);
	report_clip_statistics();
	if (visual_3d_vp)
	{
		if (memcmp(visual_3d_vp, &start_3d_vp, sizeof(VIEWPOINT)))
		{
#line 237 "\modules5\3d\pc\3dscene.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Viewpoint changed from beginning of 3d scene to end");
		}
	}
	reset_3d_object_instance_pool();
	last_number_of_objects_drawn = current_number_of_objects_drawn;
	report_sub_object_search_statistics();
	rendering_mode = 0;
}

// FUNCTION: 0x43f750
void abort_rendering_system(void)
{
	if (rendering_mode != 0)
	{
#line 275 "\modules5\3d\pc\3dscene.c"
		set_error_location(__FILE__, __LINE__, 0); error_printf("Unable to abort rendering during begin-end scene");
	}
}

// FUNCTION: 0x43f780
void flush_rendering_system(void)
{
}

// FUNCTION: 0x43f790
void wait_rendering_system(void)
{
}

// FUNCTION: 0x43f7a0
void set_render_system_object_interrupt_mode(int flag)
{
	render_system_object_interrupt_mode = flag;
}

// FUNCTION: 0x43f7b0
void setup_environment_lights_in_scene(ENV_3D *env)
{
	reset_light_3d_sources_in_3d_scene();
	if (env->lightmode == 1)
		insert_main_3d_light_into_3d_scene(&env->main_light_direction);
}

// FUNCTION: 0x43f7d0
void reset_scene_shadows(void)
{
	number_of_scene_shadows_used = 0;
}

// FUNCTION: 0x43f7e0
SCENE_SHADOW *get_object_3d_shadow(void)
{
	int index = number_of_scene_shadows_used;
	SCENE_SHADOW *shadow = &scene_shadows[index];

	number_of_scene_shadows_used = index + 1;
	return shadow;
}

// FUNCTION: 0x43f810
void set_current_render_primitive_system(int system)
{
	perspective_projection = system;
}

// FUNCTION: 0x43f820
int get_current_render_primitive_system(void)
{
	return perspective_projection;
}
