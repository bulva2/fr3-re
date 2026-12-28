/* Original names and file unknown (names are addresses). */

extern int begin_d3d_scene(void);
extern void begin_d3d_statistics(int a);
extern void reset_clip_statistics(void);
extern void set_fog_render_states(void);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_texture_stage_state(int a, int b, int c);
extern void set_d3d_render_state_without_flush(int a, int b);
extern void end_d3d_scene(void);
extern void end_d3d_statistics(int a);
extern void report_clip_statistics(void);

int rendering_mode = 0;

// FUNCTION: 0x428ec0
int begin_2d_rendering(void)
{
	int result = begin_d3d_scene();

	if (!result)
		return result;
	begin_d3d_statistics(1);
	reset_clip_statistics();
	set_fog_render_states();
	set_d3d_alpha_fog_zbuffer(0, 0, 1, 1);
	set_d3d_texture_stage_state(0, 1, 4);
	set_d3d_texture_stage_state(0, 2, 2);
	set_d3d_texture_stage_state(0, 3, 0);
	set_d3d_texture_stage_state(0, 4, 4);
	set_d3d_texture_stage_state(0, 5, 2);
	set_d3d_texture_stage_state(0, 6, 0);
	set_d3d_texture_stage_state(1, 1, 1);
	set_d3d_texture_stage_state(1, 4, 1);
	set_d3d_render_state_without_flush(0x18, 0);
	set_d3d_render_state_without_flush(0x16, 3);
	rendering_mode = 1;
	return result;
}

// FUNCTION: 0x428fa0
void end_2d_rendering(void)
{
	end_d3d_scene();
	end_d3d_statistics(1);
	report_clip_statistics();
	rendering_mode = 0;
}
