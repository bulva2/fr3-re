/* Original names and file unknown (names are addresses). */

extern int func_414a90(void);
extern void func_415e80(int a);
extern void reset_clip_statistics(void);
extern void func_414cf0(void);
extern void set_d3d_alpha_fog_zbuffer(int a, int b, int c, int d);
extern void set_d3d_texture_stage_state(int a, int b, int c);
extern void set_d3d_render_state_without_flush(int a, int b);
extern void func_414b10(void);
extern void func_415eb0(int a);
extern void report_clip_statistics(void);

int data_58f394 = 0;

// FUNCTION: 0x428ec0
int func_428ec0(void)
{
	int result = func_414a90();

	if (!result)
		return result;
	func_415e80(1);
	reset_clip_statistics();
	func_414cf0();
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
	data_58f394 = 1;
	return result;
}

// FUNCTION: 0x428fa0
void func_428fa0(void)
{
	func_414b10();
	func_415eb0(1);
	report_clip_statistics();
	data_58f394 = 0;
}
