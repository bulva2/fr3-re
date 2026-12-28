/* Original names and file unknown (names are addresses). */

#include <3drelist.h>
#include <3denvset.h>

typedef struct
{
	char unknown[0x50];
	int data_50;
	int data_54;
	int data_58;
	int data_5c;
} INSTANCE_4371A0;

extern INSTANCE_4371A0 *create_temporary_3d_object_instance(int object);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_render_state(int a, int b);
extern void draw_3d_translucent_scene(void);
extern void draw_3d_object(INSTANCE_4371A0 *instance, float time);
extern void initialise_geometry_buffers(void);
extern void draw_geometry_buffers(void);
extern void draw_translucent_geometry_buffers(void);

// FUNCTION: 0x4371a0
void draw_3d_horizon_object(int object)
{
	INSTANCE_4371A0 *instance = create_temporary_3d_object_instance(object);

	instance->data_50 = 0;
	instance->data_54 = 0;
	instance->data_58 = 0;
	instance->data_5c = 0;
	set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 0, 0);
	initialise_geometry_buffers();
	set_d3d_render_state(0x88, 1);
	set_d3d_render_state(0x89, 1);
	set_d3d_render_state(0xa8, 7);
	draw_3d_object(instance, 0.0f);
	draw_translucent_geometry_buffers();
	draw_geometry_buffers();
	draw_3d_translucent_scene();
	clear_3d_scene_nonzbuffered_objects();
	set_d3d_alpha_fog_zbuffer(0, active_3d_environment->fogmode != 2, 1, 1);
}
