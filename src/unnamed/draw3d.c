/* What the 3D side of the game draws each frame: the sectors and objects of the track, the cars, the particles and the effects
   on top of them. Original range 0x51a920-0x51c6e8, name of the file unknown (FR2's unnamed file 500); the names of the
   functions are from FR2 where it has them. */

#include <string.h>
#include <math.h>
#include <app3d.h>
#include <entity.h>
#include <ent_data.h>
#include <director.h>
#include <drafting.h>
#include <fontsys.h>
#include <gameflow.h>
#include <misc3d.h>
#include <screen.h>
#include <3drelist.h>
#include <flares.h>
#include <colour.h>
#include <matrix.h>
#include <trackdb.h>
#include <tracklin.h>
#include <d3dinfo.h>
#include <replay.h>

#define PI 3.14159265359
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))
#define VECTOR_ADD(v, a, b) ((v).x = (a).x + (b).x, (v).y = (a).y + (b).y, (v).z = (a).z + (b).z, (v).w = (a).w + (b).w)
#define MAX_VISIBLE_SECTORS 1024

/* known members only */
typedef struct
{
	int unknown_0;
	float width;
	int unknown_8;
	float height;
} OBJECT_3D_BOUNDS;

extern void *application_name_box_graphic;
extern int number_of_application_car_objects;
extern int number_of_application_misc_objects;
extern void *main_3d_env;

extern unsigned int get_renderer_type(void);
extern void set_d3d_sampler_state_without_flush(int stage, int state, unsigned int value);
extern void clear_render_target(RGB_COLOUR colour);
extern void clear_render_target_alpha(RGB_COLOUR colour);
extern void set_render_target(void *target);
extern void draw_3d_texture_rectangle(VECTOR *a, VECTOR *b, VECTOR *position, RGB_COLOUR colour, TEXTURE *texture);
extern void draw_texture_graphic(float x1, float y1, float x2, float y2, void *graphic, RGB_COLOUR colour);
extern void clear_depth_buffer(void);
extern void clear_depth_buffer_to_z(float distance);
extern void draw_debug_lines(void);
extern void draw_debug_objects(void);
extern void set_3d_fogmode(void *lights, int mode);
extern void set_3d_fog_distances(void *lights, float near_distance, float far_distance);
extern int get_2d_screen_coordinates_from_3d_view_position(VECTOR *screen_position, VECTOR view_position);
extern void set_minimum_scene_approximation_number(int x);
extern void set_scene_approximation_number_adjustment(int x);
extern void draw_3d_horizon_object(object_3d_id_number id);
extern VECTOR get_position_3d_view_position(VECTOR position);
extern OBJECT_3D_BOUNDS *get_object_3d_bounding_box(object_3d_id_number id);
extern float get_object_3d_radius(object_3d_id_number id);
extern int begin_rendering_system(void);
extern void end_rendering_system(void);
extern void flush_rendering_system(void);
extern void wait_rendering_system(void);
extern void insert_object_into_3d_scene(void *instance);
extern void draw_3d_scene(int x);
extern void draw_3d_translucent_scene(void);
extern void set_object_3d_unread_flag_a(int enabled);
extern void set_object_3d_unread_flag_j(int enabled);
extern void set_object_3d_track_speculars_enabled(int enabled);
extern void set_object_3d_unread_flag_b(int enabled);
extern void set_3d_current_specular_texture(void *texture);
extern void *get_3d_current_specular_texture(void);
extern void *get_3d_environment_map_texture(int player_index);
extern void set_current_3d_flare_list(void *flare_list);
extern void render_3d_light_flares(void);
extern void render_3d_track_specular(void *x, VECTOR *position, RGB_COLOUR *colour, float strength);
extern void set_lens_reflections_enabled(int x);
extern void draw_3d_special_effects(float delta_time);
extern void set_3d_effects_active(int effect);
extern void set_3d_effects_inactive(int effect);
extern void set_heat_haze_strength(float x);
extern void set_heat_haze_depth(float x);
extern void set_depth_of_field_strength(float x);
extern void set_depth_of_field_depth(float x);
extern void draw_bloom(RGB_COLOUR colour);
extern void draw_speed_streaks(float x1, float y1, float x2, float y2, float centre_x, float centre_y, RGB_COLOUR centre_colour,
	RGB_COLOUR colour, float strength);
extern void draw_boost_effect(float x, float strength);
extern void update_boost_effect_screen(void);
extern void stop_boost_effect(void);
extern void set_track_light_settings(void *lights);
extern void insert_car_projections_into_track(OBJECT_3D_INSTANCE *inst3d, int shadow_index);
extern int scan_track_sectors_into_3d_scene(int player_index, int radius, VECTOR *scan_origin, VISIBLE_SECTOR *sectors, int max_sectors);
extern void scan_track_objects_into_3d_scene(int player_index, VISIBLE_SECTOR *sectors, int number_of_sectors, int x);
extern void draw_3d_track_light_flares(VISIBLE_SECTOR *sectors, int number_of_sectors);
extern void draw_particle_system(int flags);
extern void draw_player_snow(int player_index);
extern void draw_sparks(void);
extern void draw_leaf_areas(void);
extern void draw_leaf_trail(void);
extern void render_tyremarks(void);
extern void clear_sector_tyremarks(void);
extern int get_camera_entity_group(ENTITY *en);
extern int get_camera_follows_subject(ENTITY *camera_en, ENTITY *en);
extern int get_car_player_names_visible(void);
extern wchar_t *get_car_player_name(ENTITY *en);
extern int get_car_needs_target_icon(ENTITY *camera_en, ENTITY *en);
extern int get_car_needs_player_icon(ENTITY *camera_en, ENTITY *en);
extern int get_director_camera_depth_of_field(ENTITY *director, float *depth, float *intensity);
extern int get_director_camera_heat_haze(ENTITY *director, float *intensity);
extern ENTITY *get_session_entity(void);
extern void visual_update_entity_3d_objects(void);
extern int get_time_acceleration_loop_iterations(void);

VISIBLE_SECTOR visible_sectors[MAX_VISIBLE_SECTORS];
int number_of_visible_sectors;

void draw_application_horizon_objects(void);
void assign_application_car_shadows(void);
void draw_application_track_sectors(void);
void draw_application_track_objects(void);
void draw_application_misc_3d_objects(void);
void draw_application_3d_objects(void);
void draw_application_translucent_lists(void);
void draw_application_3d_fog_effect(void);
void draw_application_light_flare_systems(void);
void draw_application_3d_special_effect_layers(void);
void draw_application_3d_drafting_effect(void);
void draw_application_boost_effects(void);
void draw_application_boost_speed_streaks(void);
void draw_application_particle_systems(void);
void draw_application_player_names(void);
void draw_application_car_icons(void);
void draw_application_debug_objects(void);

// FUNCTION: 0x51a920
void begin_application_render_target(APPLICATION_RENDER_SETTINGS *render_info, int clear_screen, int clear_z_buffer, int x)
{
	set_render_target(render_info->texture);
	if (clear_screen)
	{
		RGB_COLOUR colour = sys_col_black;

		colour.a = 0;
		clear_render_target(colour);
	}
	if (clear_z_buffer)
	{
		switch (get_renderer_type())
		{
			case 3:
			case 4:
				{
					RGB_COLOUR colour = sys_col_black;

					colour.a = 0;
					clear_render_target_alpha(colour);
					break;
				}
		}
	}
	if (x)
		clear_depth_buffer();
}

// FUNCTION: 0x51a990
void update_application_3d_scene(void)
{
	reset_light_flares();
	number_of_visible_sectors = 0;
	visual_update_entity_3d_objects();
	set_track_light_settings(main_3d_env);
	update_render_target_system();
}

// FUNCTION: 0x51a9c0
void reset_application_render_target(void)
{
	set_render_target((void *)main_screen);
}

// FUNCTION: 0x51a9d0
void draw_application_3d_scene(void)
{
	update_application_dynamic_objects(get_time_acceleration_loop_iterations() * game_delta_time);
	update_track_animated_textures(get_time_acceleration_loop_iterations() * game_delta_time);
	if (application_render_setting_table[0][RENDER_TARGET_MAIN].valid)
		update_track_animated_objects(1, &application_render_setting_table[0][RENDER_TARGET_MAIN].vp.position);
	update_application_3d_scene();
	draw_application_create_car_lists();
	draw_application_horizon_objects();
	assign_application_car_shadows();
	draw_application_track_sectors();
	draw_application_track_objects();
	draw_application_misc_3d_objects();
	draw_application_debug_objects();
	draw_application_3d_objects();
	draw_application_translucent_lists();
	draw_application_3d_fog_effect();
	draw_application_light_flare_systems();
	draw_application_particle_systems();
	draw_application_player_names();
	draw_application_car_icons();
	draw_application_3d_special_effect_layers();
	draw_application_3d_drafting_effect();
	if (d3d.target_texture)
		draw_application_boost_effects();
	else
		draw_application_boost_speed_streaks();
	reset_application_render_target();
}

// FUNCTION: 0x51aab0
void draw_application_3d_object_instance(void *instance)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[0][RENDER_TARGET_MAIN];

	if (render_info->valid && render_info->drawable)
	{
		set_minimum_scene_approximation_number(0);
		set_scene_approximation_number_adjustment(0);
		set_3d_current_specular_texture(get_misc_3d_environment_texture());
		set_current_3d_render_list(render_info->render_list);
		set_application_3d_environment_settings(render_info, 4);
		begin_application_render_target(render_info, 0, 0, 1);
		if (begin_rendering_system())
		{
			insert_object_into_3d_scene(instance);
			draw_3d_scene(1);
			end_rendering_system();
		}
	}
}

// FUNCTION: 0x51ab40
void draw_application_horizon_objects(void)
{
	int player_index;
	RGB_COLOUR colour;
	int render_target;
	void *texture;
	float fog;

	texture = get_3d_current_specular_texture();
	set_3d_current_specular_texture(0);
	colour = get_track_fog_colour();
	fog = (float)colour.a * (1.0f / 255.0f);
	if (fog == 0.0f)
		fog = 1.0f;
	if (get_track_pc_full_fog_flag())
		set_3d_fog_distances(main_3d_env, get_track_fog_start(), get_track_fog_end());
	else if (OBJECT_3D_ID_VALID(get_track_horizon_id()))
		set_3d_fog_distances(main_3d_env, get_track_fog_start(), get_object_3d_radius(get_track_horizon_id()) / fog);
	else
		set_3d_fog_distances(main_3d_env, get_track_fog_start(), 4000.0f / fog);
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				set_current_3d_render_list(render_info->render_list);
				set_application_3d_environment_settings(render_info, 4);
				if (render_target == RENDER_TARGET_MAIN)
				{
					if (player_index == 0)
						begin_application_render_target(render_info, 1, 1, 1);
					else
						begin_application_render_target(render_info, 0, 0, 1);
				}
				else
					begin_application_render_target(render_info, 1, 1, 1);
				if (begin_rendering_system())
				{
					switch (render_target)
					{
						case RENDER_TARGET_MIRROR:
							clear_depth_buffer_to_z(210.0f);
							set_current_3d_flare_list(render_info->flare_list);
							insert_track_light_flares();
							if (OBJECT_3D_ID_VALID(get_track_horizon_id()))
								draw_3d_horizon_object(get_track_horizon_id());
							break;
						case RENDER_TARGET_MAIN:
						default:
							set_current_3d_flare_list(render_info->flare_list);
							insert_track_light_flares();
							if (OBJECT_3D_ID_VALID(get_track_horizon_id()))
								draw_3d_horizon_object(get_track_horizon_id());
							break;
						case RENDER_TARGET_ENVMAP:
							if (OBJECT_3D_ID_VALID(get_track_mini_horizon_id()))
								draw_3d_horizon_object(get_track_mini_horizon_id());
							break;
					}
					end_rendering_system();
				}
			}
		}
	set_3d_current_specular_texture(texture);
}

// FUNCTION: 0x51adb0
void assign_application_car_shadows(void)
{
	int shadow_index;
	int player_index;
	int shadow_count;
	int max_shadows;
	VIEW_CAR *car;
	int loop;

	for (loop = 0; loop < number_of_application_car_objects; loop++)
	{
		application_car_objects[loop].shadow_index = -1;
		application_car_objects[loop].visible = 0;
	}
	if (get_application_main_render_target_count() > 1)
		max_shadows = 2;
	else
		max_shadows = 4;
	shadow_index = 0;
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];

		// These and the ones at the end store nothing the loop needs, but the size of its body decides an operand order below.
		car = NULL;
		shadow_count = 0;
		if (render_info->valid && render_info->drawable)
		{
			shadow_count = 0;
			car = render_info->first_car;
			while (car && shadow_count < max_shadows)
			{
				if (car->state->shadow_index == -1)
				{
					car->state->shadow_index = shadow_index + shadow_count;
					shadow_count++;
				}
				if (get_camera_follows_subject(render_info->camera_en, car->state->en))
					car->state->visible = 1;
				car = car->next;
			}
			shadow_index += shadow_count;
			car = NULL;
			shadow_count = 0;
		}
	}
	process_shadows();
}

// FUNCTION: 0x51aed0
void draw_application_track_sectors(void)
{
	void *texture = get_3d_current_specular_texture();
	RGB_COLOUR colour;
	float fog;
	float bias;
	int player_index;
	int render_target;

	set_3d_current_specular_texture(0);
	colour = get_track_fog_colour();
	fog = (float)colour.a * (1.0f / 255.0f);
	if (fog == 0.0f)
		fog = 1.0f;
	if (get_track_pc_full_fog_flag())
		set_3d_fog_distances(main_3d_env, get_track_fog_start(), get_track_fog_end());
	else
		set_3d_fog_distances(main_3d_env, get_track_fog_start(), 1000.0f / fog);
	bias = -1.0f;
	set_d3d_sampler_state_without_flush(0, 8, *(unsigned int *)&bias);
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				set_current_3d_flare_list(render_info->flare_list);
				set_current_3d_render_list(render_info->render_list);
				if (render_target == RENDER_TARGET_MAIN)
					set_application_3d_environment_settings(render_info, 3);
				else
					set_application_3d_environment_settings(render_info, 4);
				begin_application_render_target(render_info, 0, 1, 0);
				if (begin_rendering_system())
				{
					VECTOR *scan_origin;
					int number_of_sectors;

					switch (render_target)
					{
						VIEW_CAR *car;

						case RENDER_TARGET_MIRROR:
							set_object_3d_unread_flag_b(0);
							set_object_3d_track_speculars_enabled(1);
							set_object_3d_unread_flag_j(1);
							set_object_3d_unread_flag_a(1);
							scan_origin = get_render_target_scan_origin(render_info);
							number_of_sectors = scan_track_sectors_into_3d_scene(player_index, render_info->sector_scan_radius, scan_origin,
								&visible_sectors[number_of_visible_sectors], MAX_VISIBLE_SECTORS - number_of_visible_sectors);
							break;
						case RENDER_TARGET_MAIN:
						default:
							set_object_3d_unread_flag_b(1);
							set_object_3d_track_speculars_enabled(1);
							set_object_3d_unread_flag_j(1);
							set_object_3d_unread_flag_a(1);
							scan_origin = get_render_target_scan_origin(render_info);
							number_of_sectors = scan_track_sectors_into_3d_scene(player_index, render_info->sector_scan_radius, scan_origin,
								&visible_sectors[number_of_visible_sectors], MAX_VISIBLE_SECTORS - number_of_visible_sectors);
							for (car = render_info->first_car; car; car = car->next)
								insert_car_projections_into_track(car->inst3d, car->state->shadow_index);
							break;
						case RENDER_TARGET_ENVMAP:
							set_object_3d_unread_flag_b(0);
							set_object_3d_track_speculars_enabled(0);
							set_object_3d_unread_flag_j(0);
							set_object_3d_unread_flag_a(0);
							scan_origin = get_render_target_scan_origin(render_info);
							number_of_sectors = scan_track_sectors_into_3d_scene(player_index, render_info->sector_scan_radius, scan_origin,
								&visible_sectors[number_of_visible_sectors], MAX_VISIBLE_SECTORS - number_of_visible_sectors);
							break;
					}
					render_info->visible_sector_offset = number_of_visible_sectors;
					render_info->number_of_visible_sectors = number_of_sectors;
					number_of_visible_sectors += number_of_sectors;
					if (get_track_sun_reflection_flare_texture())
					{
						VECTOR sun_position = get_track_sun_position();
						RGB_COLOUR sun_colour = get_track_light_diffuse_colour();

						render_3d_track_specular(get_track_sun_reflection_flare_texture(), &sun_position, &sun_colour, 1.0f);
					}
					draw_3d_scene(0);
					render_tyremarks();
					clear_sector_tyremarks();
					if (render_target == RENDER_TARGET_MAIN && ((SESSION_ENTITY *)get_session_entity()->data)->racing_line_visible_flag)
						draw_track_racing_line(scan_origin);
					end_rendering_system();
				}
			}
		}
	set_3d_current_specular_texture(texture);
}

// FUNCTION: 0x51b1f0
void draw_application_track_objects(void)
{
	void *texture = get_3d_current_specular_texture();
	float bias;
	int render_target;
	int player_index;

	set_3d_current_specular_texture(0);
	bias = -1.0f;
	set_d3d_sampler_state_without_flush(0, 8, *(unsigned int *)&bias);
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				set_current_3d_render_list(render_info->render_list);
				if (render_target == RENDER_TARGET_MAIN)
					set_application_3d_environment_settings(render_info, 3);
				else
					set_application_3d_environment_settings(render_info, 4);
				begin_application_render_target(render_info, 0, 1, 0);
				if (begin_rendering_system())
				{
					switch (render_target)
					{
						case RENDER_TARGET_MIRROR:
							scan_track_objects_into_3d_scene(player_index, &visible_sectors[render_info->visible_sector_offset], render_info->number_of_visible_sectors, 1);
							break;
						case RENDER_TARGET_MAIN:
						default:
							scan_track_objects_into_3d_scene(player_index, &visible_sectors[render_info->visible_sector_offset], render_info->number_of_visible_sectors, 0);
							break;
						case RENDER_TARGET_ENVMAP:
							scan_track_objects_into_3d_scene(player_index, &visible_sectors[render_info->visible_sector_offset], render_info->number_of_visible_sectors, 1);
							break;
					}
					draw_3d_scene(0);
					end_rendering_system();
				}
			}
		}
	set_3d_current_specular_texture(texture);
}

// FUNCTION: 0x51b330
void draw_application_misc_3d_objects(void)
{
	if (number_of_application_misc_objects)
	{
		int render_target;
		int player_index;

		for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
			for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
			{
				APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

				if (render_info->valid && render_info->drawable)
				{
					set_current_3d_render_list(render_info->render_list);
					set_application_3d_environment_settings(render_info, 4);
					begin_application_render_target(render_info, 0, 0, 0);
					if (begin_rendering_system())
					{
						switch (render_target)
						{
							case RENDER_TARGET_MAIN:
							case RENDER_TARGET_MIRROR:
								scan_misc_object_sectors(render_info);
								break;
						}
						draw_3d_scene(0);
						end_rendering_system();
					}
				}
			}
	}
}

// FUNCTION: 0x51b3e0
void draw_application_3d_objects(void)
{
	int player_index;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		int render_target;

		set_application_car_objects_translucency(player_index);
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				set_3d_current_specular_texture(get_3d_environment_map_texture(player_index));
				switch (render_target)
				{
					case RENDER_TARGET_MAIN:
					case RENDER_TARGET_MIRROR:
						set_current_3d_render_list(render_info->render_list);
						set_application_3d_environment_settings(render_info, 4);
						begin_application_render_target(render_info, 0, 0, 0);
						if (begin_rendering_system())
						{
							assign_car_shadow_textures(render_info);
							draw_3d_scene(0);
							end_rendering_system();
						}
						break;
				}
			}
		}
	}
}

// FUNCTION: 0x51b4b0
void draw_application_translucent_lists(void)
{
	int player_index;

	set_3d_fogmode(main_3d_env, 2);
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		int render_target;

		set_application_car_objects_translucency(player_index);
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				set_3d_current_specular_texture(get_3d_environment_map_texture(player_index));
				set_current_3d_render_list(render_info->render_list);
				set_application_3d_environment_settings(render_info, 4);
				begin_application_render_target(render_info, 0, 0, 0);
				if (begin_rendering_system())
				{
					draw_3d_translucent_scene();
					clear_3d_scene_nonzbuffered_objects();
					end_rendering_system();
				}
			}
		}
	}
}

// FUNCTION: 0x51b580
void draw_application_3d_fog_effect(void)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[0][RENDER_TARGET_MAIN];

	if (render_info->valid && render_info->drawable)
	{
		set_application_3d_environment_settings(render_info, 4);
		begin_application_render_target(render_info, 0, 0, 0);
		if (begin_rendering_system())
		{
			draw_bloom(get_track_light_diffuse_colour());
			end_rendering_system();
		}
	}
}

// FUNCTION: 0x51b5e0
void draw_application_light_flare_systems(void)
{
	int player_index;
	int render_target;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				switch (render_target)
				{
					case RENDER_TARGET_MAIN:
					case RENDER_TARGET_MIRROR:
						set_current_3d_render_list(render_info->render_list);
						set_application_3d_environment_settings(render_info, 4);
						begin_application_render_target(render_info, 0, 0, 0);
						if (begin_rendering_system())
						{
							set_current_3d_flare_list(render_info->flare_list);
							if (render_target == RENDER_TARGET_MAIN)
								set_lens_reflections_enabled(1);
							else
								set_lens_reflections_enabled(0);
							render_3d_light_flares();
							draw_3d_track_light_flares(&visible_sectors[render_info->visible_sector_offset], render_info->number_of_visible_sectors);
							end_rendering_system();
						}
						break;
				}
			}
		}
}

// FUNCTION: 0x51b6c0
void draw_application_3d_special_effect_layers(void)
{
	float heat_haze_intensity;
	float dof_intensity;
	int heat_haze_active;
	float dof_depth;
	APPLICATION_RENDER_SETTINGS *render_info;
	ENTITY *session = get_session_entity();
	int dof_active;
	int player_index;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		ENTITY *director = get_director_entity(session, player_index);

		render_info = &application_render_setting_table[player_index][RENDER_TARGET_MIRROR];
		dof_active = 0;
		heat_haze_active = 0;
		if (render_info->valid && render_info->drawable)
		{
			set_application_3d_environment_settings(render_info, 4);
			begin_application_render_target(render_info, 0, 0, 0);
			if (director)
				heat_haze_active = get_director_camera_heat_haze(director, &heat_haze_intensity);
			if (heat_haze_active == 1)
			{
				set_3d_effects_active(1);
				set_heat_haze_strength(heat_haze_intensity);
				set_heat_haze_depth(25.0f);
			}
			else
				set_3d_effects_inactive(1);
			if (director)
				dof_active = get_director_camera_depth_of_field(director, &dof_intensity, &dof_depth);
			if (dof_active == 1)
			{
				set_3d_effects_active(2);
				set_depth_of_field_strength(dof_intensity);
				set_depth_of_field_depth(dof_depth);
			}
			else
				set_3d_effects_inactive(2);
			if (begin_rendering_system())
			{
				draw_3d_special_effects(game_delta_time);
				end_rendering_system();
			}
		}
	}
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		int dof_active = 0;
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];
		ENTITY *director = get_director_entity(session, player_index);

		if (render_info->valid && render_info->drawable)
		{
			set_application_3d_environment_settings(render_info, 4);
			begin_application_render_target(render_info, 0, 0, 0);
			set_3d_effects_inactive(1);
			if (director)
				dof_active = get_director_camera_depth_of_field(director, &dof_intensity, &dof_depth);
			if (dof_active == 1)
			{
				set_3d_effects_active(2);
				set_depth_of_field_strength(dof_intensity);
				set_depth_of_field_depth(dof_depth);
			}
			else
				set_3d_effects_inactive(2);
			if (begin_rendering_system())
			{
				draw_3d_special_effects(game_delta_time);
				end_rendering_system();
			}
		}
	}
}

// FUNCTION: 0x51b8b0
void draw_application_3d_drafting_effect(void)
{
	int effect_enabled = 0;
	int player_index;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		if (get_application_drafting_effect_enabled(player_index))
		{
			effect_enabled = 1;
			break;
		}
	if (!effect_enabled)
		return;
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];

		if (get_application_drafting_effect_enabled(player_index) && render_info->valid && render_info->drawable)
		{
			set_application_3d_environment_settings(render_info, 4);
			begin_application_render_target(render_info, 0, 0, 0);
			if (begin_rendering_system())
			{
				float effect_strength = get_application_drafting_effect_strength(player_index);
				float x1;
				float y1;
				float x2;
				RGB_COLOUR effect_colour = get_application_drafting_effect_colour(player_index);
				float y2;
				float centre_x;
				float centre_y;
				RGB_COLOUR centre_colour = scale_rgb_colour(effect_colour, 0.25f);

				x1 = render_info->viewport_x1;
				x2 = render_info->viewport_x2;
				y1 = render_info->viewport_y1;
				y2 = render_info->viewport_y2;
				centre_x = (x1 + x2) * 0.5f;
				centre_y = (y1 + y2) * 0.5f;
				draw_speed_streaks(x1, y1, x2, y2, centre_x, centre_y, centre_colour, effect_colour, effect_strength);
				end_rendering_system();
			}
		}
	}
}

// FUNCTION: 0x51b9c0
void draw_application_boost_effects(void)
{
	float strengths[MAX_PLAYERS];
	ENTITY *session = get_session_entity();
	float boost;
	int active = 0;

	if (session && !((SESSION_ENTITY *)session->data)->ingame_paused_flag)
	{
		int player_index;
		APPLICATION_RENDER_SETTINGS *render_info;
		float strength;

		for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		{
			render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];
			if (render_info->valid && render_info->drawable)
			{
				switch (get_camera_entity_group(render_info->camera_en))
				{
					case 1:
					case 2:
					case 3:
						{
							ENTITY *director = fn_get_entity_parent[render_info->camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](
								render_info->camera_en, LIST_TYPE_DIRECTOR_CAMERA);
							ENTITY *car = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](
								director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

							strength = ((CAR_ENTITY *)car->data)->super_start_strength;
							if (strength > 0.0f)
							{
								active = 1;
								strengths[player_index] = strength;
							}
							break;
						}
				}
			}
		}
		if (!active)
		{
			stop_boost_effect();
			return;
		}
		for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		{
			render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];
			if (render_info->valid && render_info->drawable)
			{
				strength = strengths[player_index];
				if (strength > 0.0f)
				{
					set_application_3d_environment_settings(render_info, 4);
					begin_application_render_target(render_info, 0, 0, 0);
					if (begin_rendering_system())
					{
						boost = get_boost_effect_time();
						draw_boost_effect(boost, strength);
						end_rendering_system();
					}
				}
			}
		}
		if (begin_rendering_system())
		{
			update_boost_effect_screen();
			end_rendering_system();
		}
	}
}

// FUNCTION: 0x51bb30
void draw_application_boost_speed_streaks(void)
{
	int player_index;
	RGB_COLOUR centre_colour;
	RGB_COLOUR edge_colour;
	float x1;
	float y1;
	float x2;
	float y2;
	float centre_x;
	float centre_y;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info;

		render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];
		if (render_info->valid && render_info->drawable)
		{
			CAMERA_ENTITY *camera = (CAMERA_ENTITY *)render_info->camera_en->data;
			float strength;

			switch (camera->group)
			{
				case 1:
				case 2:
				case 3:
					{
						ENTITY *director = fn_get_entity_parent[render_info->camera_en->type][LIST_TYPE_DIRECTOR_CAMERA](
							render_info->camera_en, LIST_TYPE_DIRECTOR_CAMERA);
						ENTITY *car = fn_get_entity_first_child[director->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](
							director, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);

						strength = ((CAR_ENTITY *)car->data)->super_start_strength;
						if (strength > 0.0f)
						{
							set_application_3d_environment_settings(render_info, 4);
							begin_application_render_target(render_info, 0, 0, 0);
							if (begin_rendering_system())
							{
								centre_colour.r = 30;
								centre_colour.g = 10;
								centre_colour.b = 40;
								centre_colour.a = 255;
								edge_colour.r = 200;
								edge_colour.g = 160;
								edge_colour.b = 60;
								edge_colour.a = 255;
								centre_colour = scale_rgb_colour(centre_colour, strength);
								edge_colour = scale_rgb_colour(edge_colour, strength);
								x1 = render_info->viewport_x1;
								x2 = render_info->viewport_x2;
								y1 = render_info->viewport_y1;
								y2 = render_info->viewport_y2;
								centre_x = (x1 + x2) * 0.5f;
								centre_y = (y1 + y2) * 0.5f;
								draw_speed_streaks(x1, y1, x2, y2, centre_x, centre_y, centre_colour, edge_colour, strength);
								end_rendering_system();
							}
						}
						break;
					}
			}
		}
	}
}

// FUNCTION: 0x51bcb0
void draw_application_particle_systems(void)
{
	int player_index;
	int render_target;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid && render_info->drawable)
			{
				switch (render_target)
				{
					case RENDER_TARGET_MAIN:
						set_current_3d_render_list(render_info->render_list);
						set_application_3d_environment_settings(render_info, 4);
						begin_application_render_target(render_info, 0, 0, 0);
						if (begin_rendering_system())
						{
							draw_particle_system(7);
							draw_player_snow(player_index);
							draw_leaf_trail();
							draw_leaf_areas();
							draw_sparks();
							end_rendering_system();
						}
						break;
					case RENDER_TARGET_MIRROR:
						set_current_3d_render_list(render_info->render_list);
						set_application_3d_environment_settings(render_info, 4);
						begin_application_render_target(render_info, 0, 0, 0);
						if (begin_rendering_system())
						{
							draw_particle_system(4);
							end_rendering_system();
						}
						break;
				}
			}
		}
}

// FUNCTION: 0x51bda0
void draw_application_player_names(void)
{
	VECTOR view_position;
	wchar_t *name;
	int render_target;

	if (get_car_player_names_visible())
	{
		int player_index;

		for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
			for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
			{
				VIEW_CAR *car;
				APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

				if (render_info->valid && render_info->drawable)
				{
					switch (render_target)
					{
						case RENDER_TARGET_MAIN:
						case RENDER_TARGET_MIRROR:
							set_current_3d_render_list(render_info->render_list);
							set_application_3d_environment_settings(render_info, 4);
							begin_application_render_target(render_info, 0, 0, 0);
							if (begin_rendering_system())
							{
								set_font_type(3);
								set_font_colour(sys_col_white);
								if (render_info->first_car)
								{
									car = render_info->first_car;
									while (car->next)
										car = car->next;
									while (car)
									{
										name = get_car_player_name(car->state->en);
										if (name)
										{
											VECTOR offset;
											VECTOR right_screen_position;
											VECTOR screen_position;
											VECTOR right_position;
											VECTOR position;
											RGB_COLOUR colour;
											float width;
											float length;
											float y;
											float x;
											OBJECT_3D_BOUNDS *bounds = get_object_3d_bounding_box(car->inst3d->scene_id);

											offset.x = 0.0f;
											offset.y = bounds->height * 1.05f;
											offset.z = 0.0f;
											offset.w = 0.0f;
											multiply_4d_matrix_vector(&offset, &car->inst3d->vp, &offset);
											VECTOR_ADD(position, car->inst3d->vp.position, offset);
											view_position = get_position_3d_view_position(position);
											if (get_2d_screen_coordinates_from_3d_view_position(&screen_position, view_position))
											{
												offset.x = bounds->width * 1.5f;
												offset.y = 0.0f;
												offset.z = 0.0f;
												offset.w = 0.0f;
												right_position.x = view_position.x + offset.x;
												right_position.y = view_position.y;
												right_position.z = view_position.z;
												right_position.w = view_position.w;
												get_2d_screen_coordinates_from_3d_view_position(&right_screen_position, right_position);
												x = screen_position.x;
												y = screen_position.y;
												width = (float)fabs(right_screen_position.x - screen_position.x);
												width = width > 1.0f ? width : 1.0f;
												length = get_font_string_length(name);
												if (length >= 1.0f)
												{
													float alpha;
													RGB_COLOUR shadow_colour;
													float scale = width / length;

													scale -= 0.025f;
													alpha = (float)(scale / 0.075);
													alpha = CLAMP(alpha, 0.0f, 1.0f);
													scale = CLAMP(scale, 1.0f, 5.0f);
													colour.r = 224;
													colour.g = 224;
													colour.b = 224;
													colour.a = (unsigned char)(alpha * 255.0f);
													set_font_colour(colour);
													if (colour.a >= 1)
													{
														float box_x1;
														float box_x2;
														float box_y1;
														float box_y2;
														float height = get_font_height();

														shadow_colour.r = 0;
														shadow_colour.g = 0;
														shadow_colour.b = 0;
														y -= height * scale;
														x -= length * 0.5f * scale;
														box_y2 = height * scale + (y - scale * 3.0f) + 1.0f;
														box_x1 = x - scale * 3.0f - 1.0f;
														box_y1 = y + scale * 2.5f - 1.0f;
														box_x2 = 1.0f + (length * scale + (x + scale * 3.0f));
														shadow_colour.a = (unsigned char)(alpha * 192.0f);
														draw_texture_graphic(box_x1, box_y1, box_x2, box_y2, application_name_box_graphic, shadow_colour);
														draw_scaled_text(name, x, y, 1, x, y, scale);
													}
												}
											}
										}
										car = car->prev;
									}
								}
								draw_3d_scene(0);
								end_rendering_system();
							}
							break;
					}
				}
			}
	}
}

// FUNCTION: 0x51c250
void draw_application_car_icons(void)
{
	int player_index;
	int render_target;
	double x;
	VECTOR view_position;
	TEXTURE *player_texture;
	TEXTURE *draft_texture;
	float distance;

	if (get_replay_mode() == 3)
		return;
	player_texture = get_misc_3d_player_icon_texture();
	draft_texture = get_misc_3d_draft_icon_texture();
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info;

		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			RGB_COLOUR colour;
			VECTOR screen_position;

			render_info = &application_render_setting_table[player_index][render_target];
			if (render_info->valid && render_info->drawable)
			{
				VECTOR top_left;
				VECTOR bottom_right;

				switch (render_target)
				{
					case RENDER_TARGET_MAIN:
						set_current_3d_render_list(render_info->render_list);
						set_application_3d_environment_settings(render_info, 4);
						begin_application_render_target(render_info, 0, 0, 0);
						if (begin_rendering_system())
						{
							VIEW_CAR *car;

							set_font_type(3);
							set_font_colour(sys_col_white);
							if (render_info->first_car)
							{
								car = render_info->first_car;
								while (car->next)
									car = car->next;
								for (; car; car = car->prev)
								{
									OBJECT_3D_BOUNDS *bounds;
									VECTOR offset;
									VECTOR position;
									float bob;

									bounds = get_object_3d_bounding_box(car->inst3d->scene_id);
									offset.x = 0.0f;
									offset.y = bounds->height * 1.05f;
									offset.z = 0.0f;
									offset.w = 0.0f;
									multiply_4d_matrix_vector(&offset, &car->inst3d->vp, &offset);
									VECTOR_ADD(position, car->inst3d->vp.position, offset);
									view_position = get_position_3d_view_position(position);
									if (get_2d_screen_coordinates_from_3d_view_position(&screen_position, view_position))
									{
										float height;
										float fade;

										distance = (vector_xyz_magnitude(&view_position) - 50.0f) * (1.0f / 150.0f);
										fade = 1.0f - CLAMP(distance, 0.0f, 1.0f);
										if (get_car_needs_target_icon(render_info->camera_en, car->state->en))
										{
											bob = car->state->phase;
											bob = (float)sin(bob * (float)PI);
											x = view_position.x;
											x -= 0.5;
											bottom_right.x = view_position.x + 0.5f;
											top_left.y = view_position.y + 1.0f;
											top_left.z = view_position.z;
											top_left.w = view_position.w;
											bottom_right.z = view_position.z;
											bottom_right.y = view_position.y;
											bottom_right.w = view_position.w;
											top_left.x = (float)x;
											colour.r = 255;
											colour.g = 255;
											height = bob * 2.0f;
											top_left.y += height;
											colour.b = 255;
											colour.a = (int)(fade * 255.0f);
											bottom_right.y += height;
											draw_3d_texture_rectangle(&top_left, &bottom_right, &view_position, colour, draft_texture);
										}
										if (get_car_needs_player_icon(render_info->camera_en, car->state->en))
										{
											x = view_position.x;
											x -= 0.5;
											bottom_right.x = view_position.x + 0.5f;
											top_left.z = view_position.z;
											top_left.w = view_position.w;
											bottom_right.y = view_position.y;
											bottom_right.z = view_position.z;
											bottom_right.w = view_position.w;
											top_left.y = view_position.y + 1.0f;
											top_left.x = (float)x;
											colour.r = 255;
											colour.g = 255;
											colour.b = 255;
											colour.a = (int)(fade * 255.0f);
											draw_3d_texture_rectangle(&top_left, &bottom_right, &view_position, colour, player_texture);
										}
									}
								}
							}
							draw_3d_scene(0);
							end_rendering_system();
						}
						break;
				}
			}
		}
	}
}

// FUNCTION: 0x51c670
void draw_application_debug_objects(void)
{
	int player_index;

	wait_rendering_system();
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];

		if (render_info->valid && render_info->drawable)
		{
			set_current_3d_render_list(render_info->render_list);
			set_application_3d_environment_settings(render_info, 4);
			begin_application_render_target(render_info, 0, 0, 0);
			if (begin_rendering_system())
			{
				draw_debug_lines();
				draw_debug_objects();
				draw_3d_scene(0);
				end_rendering_system();
			}
		}
	}
	flush_rendering_system();
}
