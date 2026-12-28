/* Object 59: original names and file unknown (names are addresses). */

#include <fpu.h>

extern void initialise_d3d(void);
extern void initialise_texture_system(void);
extern void flip_screen(void);

// FUNCTION: 0x41bd40
int initialise_graphics_system(void)
{
	initialise_d3d();
	initialise_texture_system();
	set_fpu_control_word();
	return 1;
}

// FUNCTION: 0x41bd60
void begin_graphics_frame(void)
{
}

// FUNCTION: 0x41bd70
void end_graphics_frame(void)
{
}

// FUNCTION: 0x41bd80
void flip_graphics_frame(void)
{
	flip_screen();
}
