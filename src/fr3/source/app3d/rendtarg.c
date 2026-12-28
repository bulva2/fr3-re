/* \fr3\source\app3d\rendtarg.c: what each player's 3D views (the main one, the mirror and the environment map) show and where.
   Original range 0x516600-0x5170de. Names are from FR2's app3d.c where it has them. */

#include <stddef.h>
#include <stddef.h>
#include <string.h>
#include <math.h>
#include <debug.h>
#include <screen.h>
#include <app3d.h>
#include <3drelist.h>

#define PI 3.14159265359
#define RAD(angle) ((angle) * (PI / 180.0))
#define NUM_VISUAL_RANGES 3

extern int application_model_detail;
extern int current_object_3d_mirror_width[2];
extern int current_object_3d_mirror_height[2];
extern int current_object_3d_envmap_width;
extern int current_object_3d_envmap_height;
extern void set_4d_identity_matrix(VIEWPOINT *vp);
extern void *get_3d_flare_list(void);
extern void *get_3d_environment_map_texture(int player_index);
extern void *get_3d_mirror_texture(int player_index);

const RENDER_TARGET_DATABASE_TYPE render_target_database[NUM_APPLICATION_RENDER_TARGETS] =
{
	{ 0, 1, 0, 2 },
	{ 1, 1, 0, 2 },
	{ 2, 0, 1, 2 }
};

float draw_distance = 800.0f;
int application_visual_range = 2;
int application_main_render_target_count = 0;

int application_sector_scan_table[MAX_PLAYERS][NUM_VISUAL_RANGES][NUM_APPLICATION_RENDER_TARGETS];

// FUNCTION: 0x516600
void initialise_application_sector_scan_table(void)
{
	int num_players;
	int visual_range;
	int render_target;

	for (num_players = 0; num_players < MAX_PLAYERS; num_players++)
		for (visual_range = 0; visual_range < NUM_VISUAL_RANGES; visual_range++)
			for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
				application_sector_scan_table[num_players][visual_range][render_target] = 0;
	application_sector_scan_table[0][0][RENDER_TARGET_MAIN] = 6;
	application_sector_scan_table[0][0][RENDER_TARGET_MIRROR] = 2;
	application_sector_scan_table[0][0][RENDER_TARGET_ENVMAP] = 2;
	application_sector_scan_table[0][1][RENDER_TARGET_MAIN] = 9;
	application_sector_scan_table[0][1][RENDER_TARGET_MIRROR] = 3;
	application_sector_scan_table[0][1][RENDER_TARGET_ENVMAP] = 3;
	application_sector_scan_table[0][2][RENDER_TARGET_MAIN] = 12;
	application_sector_scan_table[0][2][RENDER_TARGET_MIRROR] = 3;
	application_sector_scan_table[0][2][RENDER_TARGET_ENVMAP] = 4;
	application_sector_scan_table[1][0][RENDER_TARGET_MAIN] = 3;
	application_sector_scan_table[1][0][RENDER_TARGET_MIRROR] = 2;
	application_sector_scan_table[1][0][RENDER_TARGET_ENVMAP] = 1;
	application_sector_scan_table[1][1][RENDER_TARGET_MAIN] = 6;
	application_sector_scan_table[1][1][RENDER_TARGET_MIRROR] = 3;
	application_sector_scan_table[1][1][RENDER_TARGET_ENVMAP] = 2;
	application_sector_scan_table[1][2][RENDER_TARGET_MAIN] = 12;
	application_sector_scan_table[1][2][RENDER_TARGET_MIRROR] = 3;
	application_sector_scan_table[1][2][RENDER_TARGET_ENVMAP] = 3;
}

// FUNCTION: 0x5166f0
void set_environment_map_render_target(int player_index, int render_target, VIEWPOINT *vp, VIEWPOINT *target_vp, float x1,
	float y1, float x2, float y2, float width_view_angle, float height_view_angle, float distance_factor)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	if (!render_info->valid)
		return;
	memcpy(&render_info->vp, vp, sizeof(VIEWPOINT));
	render_info->x1 = x1;
	render_info->y1 = y1;
	render_info->x2 = x2;
	render_info->y2 = y2;
	render_info->view_angle = width_view_angle;
	render_info->width_view_angle = width_view_angle;
	render_info->height_view_angle = height_view_angle;
	render_info->target_vp = target_vp;
	render_info->distance_factor = distance_factor;
}

// FUNCTION: 0x5167b0
void reset_application_render_targets(void)
{
	int player_index;
	int render_target;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
			application_render_setting_table[player_index][render_target].valid = 0;
}

// FUNCTION: 0x5167f0
void create_application_render_target(int player_index, int render_target)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	memset(render_info, 0, sizeof(APPLICATION_RENDER_SETTINGS));
	if (player_index >= render_target_database[render_target].max_count)
		return;
	render_info->valid = 1;
	render_info->drawable = render_target_database[render_target].default_drawable;
	render_info->sector_scan_radius = 12;
	render_info->view_angle = (float)RAD(70.0);
	render_info->width_view_angle = (float)RAD(70.0);
	render_info->height_view_angle = (float)RAD(55.0);
	render_info->aspect_width = 1.0f;
	render_info->aspect_height = 1.0f;
	render_info->distance_factor = 1.0f;
	render_info->view_angle_mode = VIEW_ANGLE_MODE_WIDTH;
	render_info->camera_en = 0;
	render_info->render_type = render_target;
	render_info->player_index = player_index;
	set_4d_identity_matrix(&render_info->vp);
	if (render_target == RENDER_TARGET_MAIN)
		create_application_render_target(player_index, RENDER_TARGET_ENVMAP);
	switch (render_target)
	{
		case RENDER_TARGET_MAIN:
			switch (application_model_detail)
			{
				case 0:
					render_info->shadow_textures[0] = 0;
					render_info->shadow_textures[1] = 2;
					render_info->shadow_textures[2] = 2;
					render_info->shadow_textures[3] = 6;
					break;
				case 1:
				case 2:
				default:
					render_info->shadow_textures[0] = 2;
					render_info->shadow_textures[1] = 2;
					render_info->shadow_textures[2] = 2;
					render_info->shadow_textures[3] = 6;
					break;
			}
			break;
		case RENDER_TARGET_MIRROR:
			render_info->shadow_textures[0] = 0;
			render_info->shadow_textures[1] = 2;
			render_info->shadow_textures[2] = 2;
			render_info->shadow_textures[3] = 6;
			break;
		case RENDER_TARGET_ENVMAP:
			render_info->shadow_textures[0] = 0;
			render_info->shadow_textures[1] = 0;
			render_info->shadow_textures[2] = 0;
			render_info->shadow_textures[3] = 0;
			break;
		default:
#line 375 "\fr3\source\app3d\rendtarg.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Unknown render target type");
			break;
	}
}

// FUNCTION: 0x5169c0
void destroy_application_render_target(int player_index, int render_target)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->valid = 0;
	if (render_target == RENDER_TARGET_MAIN)
		destroy_application_render_target(player_index, RENDER_TARGET_ENVMAP);
}

// FUNCTION: 0x5169f0
int get_application_main_render_target_count(void)
{
	return application_main_render_target_count;
}

// FUNCTION: 0x516a00
VECTOR *get_render_target_scan_origin(APPLICATION_RENDER_SETTINGS *render_info)
{
	if (render_info->target_vp)
		return &render_info->target_vp->position;
	return &render_info->vp.position;
}

// FUNCTION: 0x516a20
void update_application_render_target_view_angles(APPLICATION_RENDER_SETTINGS *render_info)
{
	float tan_view_angle;

	if (!render_info->drawable)
		return;
	tan_view_angle = 0.0f;
	switch (render_info->view_angle_mode)
	{
		case VIEW_ANGLE_MODE_WIDTH:
			tan_view_angle = (float)tan(render_info->view_angle * 0.5f);
			render_info->width_view_angle = render_info->view_angle;
			render_info->height_view_angle = (float)atan(render_info->aspect_height / render_info->aspect_width * tan_view_angle) * 2.0f;
			break;
		case VIEW_ANGLE_MODE_4_3:
			tan_view_angle = (float)tan(render_info->view_angle * 0.5f);
			render_info->height_view_angle = (float)atan((tan_view_angle * 0.75f)) * 2.0f;
			render_info->width_view_angle = (float)atan(render_info->aspect_width / render_info->aspect_height * (tan_view_angle * 0.75f)) * 2.0f;
			break;
		case VIEW_ANGLE_MODE_HEIGHT:
			tan_view_angle = (float)tan(render_info->view_angle * 0.5f);
			render_info->height_view_angle = render_info->view_angle;
			render_info->width_view_angle = (float)atan(render_info->aspect_width / render_info->aspect_height * tan_view_angle) * 2.0f;
			break;
		default:
#line 497 "\fr3\source\app3d\rendtarg.c"
			set_error_location(__FILE__, __LINE__, 0); error_printf("Invalid View Angle Mode %d", render_info->view_angle_mode);
			break;
	}
	render_info->distance_factor = (float)tan(RAD(54.43) * 0.5) / tan_view_angle;
}

// FUNCTION: 0x516b80
void update_application_render_targets(void)
{
	int player_index;
	int render_target;

	application_main_render_target_count = 0;
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];

		if (render_info->valid && render_info->drawable)
			application_main_render_target_count++;
	}
	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
		for (render_target = 0; render_target < NUM_APPLICATION_RENDER_TARGETS; render_target++)
		{
			APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

			if (render_info->valid)
			{
				int main_render_target_count = get_application_main_render_target_count();

				if (main_render_target_count < 1)
					main_render_target_count = 1;
				render_info->sector_scan_radius =
					application_sector_scan_table[main_render_target_count - 1][application_visual_range][render_target];
				render_info->render_list = create_3d_scene_render_list();
				render_info->flare_list = get_3d_flare_list();
				switch (render_info->render_type)
				{
					case RENDER_TARGET_MAIN:
						render_info->viewport_x1 = render_info->x1;
						render_info->viewport_y1 = render_info->y1;
						render_info->viewport_x2 = render_info->x2;
						render_info->viewport_y2 = render_info->y2;
						update_application_render_target_view_angles(render_info);
						break;
					case RENDER_TARGET_MIRROR:
						render_info->viewport_x1 = 0.0f;
						render_info->viewport_y1 = 0.0f;
						render_info->viewport_x2 = (float)current_object_3d_mirror_width[0];
						render_info->viewport_y2 = (float)current_object_3d_mirror_height[0];
						update_application_render_target_view_angles(render_info);
						break;
					case RENDER_TARGET_ENVMAP:
						render_info->viewport_x1 = 0.0f;
						render_info->viewport_y1 = 0.0f;
						render_info->viewport_x2 = (float)current_object_3d_envmap_width;
						render_info->viewport_y2 = (float)current_object_3d_envmap_height;
						break;
					default:
						render_info->valid = 0;
						break;
				}
				switch (render_info->render_type)
				{
					case RENDER_TARGET_MAIN:
						render_info->texture = 0;
						break;
					case RENDER_TARGET_MIRROR:
						render_info->texture = get_3d_mirror_texture(render_info->player_index);
						if (!render_info->texture)
							render_info->valid = 0;
						break;
					case RENDER_TARGET_ENVMAP:
						render_info->texture = get_3d_environment_map_texture(render_info->player_index);
						if (!render_info->texture)
							render_info->valid = 0;
						break;
					default:
						render_info->texture = 0;
						render_info->valid = 0;
						break;
				}
			}
		}
}

// FUNCTION: 0x516d50
void update_environment_map_render_targets(void)
{
	int player_index;

	for (player_index = 0; player_index < MAX_PLAYERS; player_index++)
	{
		APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][RENDER_TARGET_MAIN];

		if (render_info->valid)
		{
			VIEWPOINT *target_vp = render_info->target_vp;
			VIEWPOINT vp;

			copy_matrix(&vp, &render_info->vp);
			set_environment_map_render_target(player_index, RENDER_TARGET_ENVMAP, &vp, target_vp, 0.0f, 0.0f, (float)current_object_3d_envmap_width,
				(float)current_object_3d_envmap_height, (float)RAD(100.0), (float)RAD(75.0), 0.25f);
		}
	}
}

// FUNCTION: 0x516dd0
void set_application_render_target_drawable(int player_index, int render_target, int drawable)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->drawable = drawable;
}

// FUNCTION: 0x516e10
void set_application_render_target_viewpoint(int player_index, int render_target, VIEWPOINT *vp)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	copy_matrix(&render_info->vp, vp);
	if (render_target == RENDER_TARGET_MIRROR)
	{
		render_info->vp.xv.x = -render_info->vp.xv.x;
		render_info->vp.xv.y = -render_info->vp.xv.y;
		render_info->vp.xv.z = -render_info->vp.xv.z;
		render_info->vp.xv.w = -render_info->vp.xv.w;
	}
}

// FUNCTION: 0x516e90
void set_application_render_target_subject_viewpoint(int player_index, int render_target, VIEWPOINT *vp)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->target_vp = vp;
}

// FUNCTION: 0x516ed0
void set_application_render_target_camera_entity(int player_index, int render_target, void *camera_en)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->camera_en = camera_en;
}

// FUNCTION: 0x516f10
void set_application_render_target_draw_area(int player_index, int render_target, float x1, float y1, float x2, float y2)
{
	float width = (float)get_screen_width(main_screen);
	float height = (float)get_screen_height(main_screen);
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->x1 = x1 * width;
	render_info->y1 = y1 * height;
	render_info->x2 = x2 * width;
	render_info->y2 = y2 * height;
}

// FUNCTION: 0x516fb0
void set_application_render_target_view_angle(int player_index, int render_target, float view_angle, int view_angle_mode)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->view_angle = view_angle;
	render_info->view_angle_mode = view_angle_mode;
}

// FUNCTION: 0x517000
void set_application_render_target_aspect(int player_index, int render_target, float width, float height)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	render_info->aspect_width = width;
	render_info->aspect_height = height;
}

// FUNCTION: 0x517050
float get_application_render_target_width_view_angle(int player_index, int render_target)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	return render_info->width_view_angle;
}

// FUNCTION: 0x517080
float get_application_render_target_height_view_angle(int player_index, int render_target)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	return render_info->height_view_angle;
}

// FUNCTION: 0x5170b0
int get_application_render_target_valid(int player_index, int render_target)
{
	APPLICATION_RENDER_SETTINGS *render_info = &application_render_setting_table[player_index][render_target];

	return render_info->valid;
}
