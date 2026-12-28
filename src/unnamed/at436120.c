/* Original names and file unknown (names are addresses). */

#include <winmain.h>
#include <3drelist.h>
#include <speedstr.h>
#include <lines3d.h>
#include <pshader.h>
#include <effwrap.h>

extern int data_58f688;
extern void initialise_3d_clip_system(void);
extern void func_43f410(void);
extern void initialise_3d_lights(void);
extern void initialise_3d_special_effects_system(void);
extern void initialise_boost_effect(void);
extern void release_vertex_shaders(void);
extern void deinitialise_3d_special_effects_system(void);
void func_436170(void);

// FUNCTION: 0x436120
void func_436120(void)
{
	initialise_3d_clip_system();
	initialise_3d_lines();
	initialise_3d_render_list_system();
	func_43f410();
	initialise_3d_lights();
	initialise_fullscreen_effects();
	initialise_3d_special_effects_system();
	initialise_speed_streaks();
	initialise_boost_effect();
	data_58f688 = 1;
	add_shutdown_function(func_436170);
}

// FUNCTION: 0x436170
void func_436170(void)
{
	deinitialise_3d_lines();
	release_vertex_shaders();
	release_pixel_shaders();
	deinitialise_3d_special_effects_system();
}

// FUNCTION: 0x436190
int func_436190(void)
{
	return data_58f688;
}
