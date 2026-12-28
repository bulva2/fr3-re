/* Original names and file unknown (names are addresses). */

#include <winmain.h>
#include <3drelist.h>
#include <speedstr.h>
#include <lines3d.h>
#include <pshader.h>
#include <effwrap.h>

int initialised_3d_system = 0;
extern void initialise_3d_clip_system(void);
extern void initialise_3d_object_instance_pool(void);
extern void initialise_3d_lights(void);
extern void initialise_3d_special_effects_system(void);
extern void initialise_boost_effect(void);
extern void release_vertex_shaders(void);
extern void deinitialise_3d_special_effects_system(void);
void deinitialise_3d_system(void);

// FUNCTION: 0x436120
void initialise_3d_system(void)
{
	initialise_3d_clip_system();
	initialise_3d_lines();
	initialise_3d_render_list_system();
	initialise_3d_object_instance_pool();
	initialise_3d_lights();
	initialise_fullscreen_effects();
	initialise_3d_special_effects_system();
	initialise_speed_streaks();
	initialise_boost_effect();
	initialised_3d_system = 1;
	add_shutdown_function(deinitialise_3d_system);
}

// FUNCTION: 0x436170
void deinitialise_3d_system(void)
{
	deinitialise_3d_lines();
	release_vertex_shaders();
	release_pixel_shaders();
	deinitialise_3d_special_effects_system();
}

// FUNCTION: 0x436190
int get_3d_system_initialised(void)
{
	return initialised_3d_system;
}
