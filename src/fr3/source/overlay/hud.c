/* \fr3\source\overlay\hud.c: the head-up display, everything drawn over the race: dials, texts, pictures and the statistics of tricks.
   The path is from the error messages; names are FR2's (overlay.c) for times, speeds and colours, otherwise ours unless hud.h says
   different. Original range 0x52ae90-0x52f5a1. */

#include <stddef.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <ai_track.h>
#include <as_spch.h>
#include <debug.h>
#include <entity.h>
#include <ent_data.h>
#include <fontsys.h>
#include <fpu.h>
#include <game.h>
#include <gamepool.h>
#include <gd_funcs.h>
#include <safemem.h>
#include <safestr.h>
#include <screen.h>
#include <snd_init.h>
#include <translat.h>
#include <ui_sys.h>
#include <vector.h>
#include <frametime.h>
#include <hud.h>

#define NUMBER_OF_HUD_ITEMS 80
#define NUMBER_OF_HUD_TEXT_ITEMS 32
#define NUMBER_OF_HUD_FONTS 6
#define NUMBER_OF_HUD_SPEEDOS 6
#define HUD_LINE_LENGTH 64
#define PI 3.14159265358979323846f
#define SPEED_UNITS_KPH 1
#define SPEED_UNITS_MPH 2
#define NUMERAL_SCALE 0.615f
#define METRES_TO_FEET 3.28084f
#define SECONDS_PER_HOUR 3600.0f
#define KILOMETRES_PER_METRE 0.001f
#define MILES_PER_METRE (1.0f / 1609.0f)
#define KILOMETRES_PER_MILE 1.609344f
#define TEXT_FEET 0x303
#define TEXT_METRES 0x308
#define TEXT_SECONDS 0x599

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define CLAMP(x, min, max) ((x) < (min) ? (min) : (x) > (max) ? (max) : (x))

typedef struct
{
	void (*gameplay_function)(ENTITY *car, int player);
	int attract_mode;
	int widescreen;
	int split_screen;
	int show;
	int mirror_enabled;
	int show_player[2];
	int number_of_players;
	int number_of_text_items;
	int unknown_28;
	float (*speed_function)(float mps);
	int speed_units;
	int speed_units_text;
	int camera_type[2];
	int super_start_text[2];
	HUD_TEXT_ITEM text_items[NUMBER_OF_HUD_TEXT_ITEMS];
	HUD_ITEM *text_list;
	HUD_ITEM *graphic_list;
	HUD_ITEM *items;
	HUD_ITEM *free_item;
	HUD_TEXT *texts;
	HUD_SCALE *scales;
} HUD_DATA;

typedef struct
{
	int index;
	int mph;
	char *mph_filename;
	int kph;
	char *kph_filename;
} HUD_SPEEDO;

/* the parts of a car's data that are used here (model.c) */
typedef struct
{
	char unknown_0[0xc];
	ENTITY *en;
	char unknown_10[0x10];
	int on_ground;
	char unknown_24[0xc];
	VECTOR *velocity;
	char unknown_34[0x4];
	VIEWPOINT *attitude;
} CAR_PHYSICS;

/* a trick: how far or how long it went on, the player's best, the last one and the time it's still shown */
typedef struct
{
	float current;
	float best;
	float last;
	float timer;
} CAR_TRICK;

typedef struct
{
	CAR_PHYSICS *physics;
	char unknown_4[0xd];
	signed char gear;
	char unknown_12[0x1e];
	float accelerator_position;
	char unknown_34[0x58];
	float flywheel_rpm;
	char unknown_90[0x54];
	float speed;
	char unknown_e8[0x15];
	unsigned char slide : 1;
	unsigned char slide_fast : 1;
	char unknown_fe[0xa];
	unsigned char show_air : 1;
	unsigned char show_drift : 1;
	unsigned char unknown_108_2 : 1;
	unsigned char show_wheel_spin : 1;
	CAR_TRICK drift;
	CAR_TRICK wheel_spin;
	CAR_TRICK air;
} CAR_MODEL;

typedef struct
{
	char unknown_0[0x30];
	float maximum_rpm;
} DATABASE_ENGINE;

typedef struct
{
	char unknown_0[0x164];
	float top_speed;
	char unknown_168[0x40];
	DATABASE_ENGINE *engine;
} CAR_DATABASE;

extern float game_delta_time;

extern int get_gameflow_number_of_players(void);
extern int get_gameflow_gameflow_type(void);
extern int get_gameflow_race_state(void);
extern int get_replay_mode(void);
extern float get_car_offset_from_centre_line(ENTITY *car);
extern int check_powered_wheels_have_traction(CAR_MODEL *car_model);
extern int get_car_model_traction_control_enabled(CAR_MODEL *car_model);
extern float draw_rotated_text(wchar_t *text, float x, float y, int render_mode, float rotation_origin_x, float rotation_origin_y, float angle);
extern void draw_texture_graphic_rotated(float x1, float y1, float x2, float y2, float centre_x, float centre_y, float angle, float aspect_ratio, void *graphic,
	RGB_COLOUR colour);
extern void initialise_track_map(float x, float y);
extern void set_track_map_position(float x, float y);
extern void deinitialise_track_map(void);
extern void draw_track_map_overlay(ENTITY *car);
extern void set_hud_items_layout(HUD_LAYOUT *layout);
extern void hud_show_message(wchar_t *text);

void create_hud_graphic(HUD_GRAPHIC *graphic, char *filename, void *collection);
void hud_draw_dials_out_car(ENTITY *car_en, CAR_MODEL *car_model, DATABASE_ENGINE *engine);
void hud_draw_dials_in_car(ENTITY *car_en, CAR_MODEL *car_model, CAR_DATABASE *car, DATABASE_ENGINE *engine);
void hud_draw_dials_split_screen(ENTITY *car_en, CAR_MODEL *car_model, DATABASE_ENGINE *engine, HUD_LAYOUT *layout);
void hud_draw_attract_mode(void);
void set_hud_aspect_multiplier(void);
void set_hud_track_map_position(int player, int camera_type);
void hud_draw_text_items(HUD_TEXT_ITEM *items, int count);
void clear_hud_text_items(HUD_TEXT_ITEM *items);
void hud_draw_text_item(HUD_TEXT_ITEM *item, RGB_COLOUR colour, int render_mode);
void hud_draw_numeral_text_item(HUD_TEXT_ITEM *item);
HUD_ITEM *add_hud_item(HUD_ITEM **list, float x, float y, RGB_COLOUR colour, int justification, float time);
void set_hud_item_text(HUD_ITEM *item, wchar_t *text, int font);
void set_hud_item_graphic(HUD_ITEM *item, HUD_GRAPHIC *graphic);
HUD_ITEM *get_free_hud_item(void);
void update_hud_items(void);

const HUD_SPEEDO hud_speedos[NUMBER_OF_HUD_SPEEDOS] =
{
	{ 0, 90, "spdn90m", 140, "spdn140k" },
	{ 1, 140, "spdn140m", 240, "spdn240k" },
	{ 2, 160, "spdn160m", 280, "spdn280k" },
	{ 3, 180, "spdn180m", 320, "spdn320k" },
	{ 4, 200, "spdn200m", 320, "spdn320k" },
	{ 5, 240, "spdn240m", 400, "spdn400k" }
};

void hud_draw_items(int draw_all);
void hud_draw_item(HUD_ITEM *item);
void set_hud_viewport(float x1, float y1, float x2, float y2);
void *hud_mph_collection = NULL;
void *hud_kph_collection = NULL;
void *hud_rev_collection = NULL;
void *hud_split_screen_rev_collection = NULL;

HUD_GRAPHIC hud_number_graphics[10];
HUD_GRAPHIC hud_start_graphics[4];
float hud_font_heights[NUMBER_OF_HUD_FONTS];
float hud_screen_ratio_scale;
float hud_one_over_screen_scale_x;
float hud_x_scale;
int hud_pixel_height;
RGB_COLOUR overlay_colour_gold;
RGB_COLOUR hud_col_icon_grey;
RGB_COLOUR hud_col_red;
RGB_COLOUR hud_col_black;
RGB_COLOUR hud_col_orange;
RGB_COLOUR hud_col_black_semi_transparent;
RGB_COLOUR hud_col_dark_gray;
RGB_COLOUR hud_col_light_blue;
RGB_COLOUR hud_col_white;
RGB_COLOUR hud_col_white_semi_transparent;
RGB_COLOUR hud_col_green;
RGB_COLOUR hud_col_blue;
HUD_GRAPHIC hud_bonus_graphics[2];
HUD_GRAPHIC hud_speedo_graphics[NUMBER_OF_HUD_SPEEDOS];
HUD_GRAPHIC hud_reverse_texture_graphic;
float hud_rev_counter_needle_y_position;
float hud_rev_needle_position_x;
HUD_GRAPHIC hud_dot_texture;
HUD_GRAPHIC hud_clip_graphic;
float hud_in_car_speedo_needle_y;
float hud_in_car_speedo_needle_x;
HUD_GRAPHIC hud_boost_bits_graphic;
HUD_GRAPHIC hud_time_panel_graphic;
HUD_GRAPHIC hud_number_colon_texture_graphic;
float hud_speedometer_y_position;
float hud_speedometer_x_position;
HUD_GRAPHIC hud_number_slash_graphic;
float hud_rev_counter_needle_in_car_x;
float hud_rev_needle_in_car_y;
float hud_y_scaling;
int hud_screen_x_size;
float hud_aspect;
float hud_rev_in_car_x;
float hud_rev_x;
float hud_rev_y_position;
float hud_x_multiplier;
float hud_one_over_y_scale;
HUD_GRAPHIC hud_speedo_graphic;
HUD_GRAPHIC hud_timer_background_texture_graphic;
HUD_GRAPHIC hud_position_panel_graphic;
HUD_GRAPHIC hud_tcs_icon_graphic;
HUD_GRAPHIC hud_main_rev_counter_4000_graphic;
HUD_GRAPHIC hud_rev_out_car_6000_graphic;
HUD_GRAPHIC hud_rev_7000_texture_graphic;
HUD_GRAPHIC hud_rev_8000_graphic;
HUD_GRAPHIC hud_rev_dial_9000_rpm_texture_graphic;
HUD_GRAPHIC hud_icon_air_graphic;
HUD_GRAPHIC hud_panel_power_over_texture_graphic;
HUD_GRAPHIC hud_boost_panel_2_graphic;
HUD_GRAPHIC overlay_wheelspin_graphic;
HUD_GRAPHIC hud_icon_speed_graphic;
HUD_GRAPHIC hud_rev_10000_graphic;
HUD_GRAPHIC hud_target_background_texture_graphic;
HUD_GRAPHIC hud_ford_racing_logo_graphic;
HUD_GRAPHIC hud_in_car_rev_counter_graphic;
HUD_GRAPHIC hud_turnaround_graphic;
HUD_GRAPHIC hud_number_n_graphic;
float hud_rev_in_car_y;
HUD_GRAPHIC hud_boost_panel_graphic;
HUD_GRAPHIC hud_needles_texture_graphic;
HUD_GRAPHIC hud_laps_panel_graphic;
HUD_GRAPHIC hud_rev_dial_out_car_texture_graphic;
HUD_GRAPHIC hud_rev_in_car_8000_graphic;
HUD_GRAPHIC hud_in_car_rev_9000_graphic;
void *hud_misc_collection;
HUD_GRAPHIC hud_in_car_rev_10000_graphic;
void *hud_panels_graphics_collection;
void *hud_attract_texture_graphics;
void *hud_numbers_collection;
MEMORY_POOL hud_system_pool;
HUD_GRAPHIC hud_message_background_graphic;
HUD_GRAPHIC hud_antilock_brakes_graphic;
HUD_GRAPHIC hud_in_car_rev_6000_graphic;
HUD_GRAPHIC hud_in_car_rev_7000_graphic;
HUD_GRAPHIC hud_in_car_rev_4000_graphic;
HUD_GRAPHIC hud_bonus_background_graphic;
HUD_GRAPHIC hud_slide_icon_texture;
HUD_DATA hud;

void hud_draw_formatted_text(float x, float y, wchar_t *text, int font, int render_mode, int justification, RGB_COLOUR colour, unsigned char scaling,
	float scale, unsigned char rotating, float angle);
void update_hud_super_start_text(int player);
void get_hud_rev_counter_graphic_out_car(HUD_GRAPHIC **graphic, float *maximum_rpm, float rpm);
void get_hud_rev_counter_graphic_in_car(HUD_GRAPHIC **graphic, float *maximum_rpm, float rpm);
void get_hud_speedo_graphic(HUD_GRAPHIC **graphic, float *maximum_speed, CAR_DATABASE *car);
float overlay_metres_per_second_to_kilometres_per_hour(float mps);
float overlay_metres_per_second_to_miles_per_hour(float mps);
void hud_draw_needle(float x, float y, float value, float maximum_value, float start_angle, float angle_range, HUD_GRAPHIC *graphic);
int hud_draw_wrong_way(float x, float y, ENTITY *car_en, HUD_GRAPHIC *graphic);
void hud_draw_track_map(ENTITY *car_en);
void hud_draw_gear(float x, float y, int gear);
void hud_draw_filled_box(float x1, float y1, float x2, float y2, RGB_COLOUR colour);
void hud_draw_car_tricks(CAR_MODEL *car_model, float drift_x, float drift_y, float air_x, float air_y, float wheel_spin_x, float wheel_spin_y);

#define SET_COLOUR(colour, red, green, blue, alpha) \
{ \
	(colour).r = (red); \
	(colour).g = (green); \
	(colour).b = (blue); \
	(colour).a = (alpha); \
}

// FUNCTION: 0x52ae90
void initialise_hud_system(void)
{
	hud_system_pool = get_game_memory_pool(0x3d);
	initialise_hud_layouts();
	SET_COLOUR(hud_col_red, 0x9b, 0x17, 0x34, 0xff);
	SET_COLOUR(hud_col_blue, 0x46, 0x8e, 0xe7, 0xff);
	SET_COLOUR(hud_col_dark_gray, 0x32, 0x32, 0x32, 0xff);
	SET_COLOUR(hud_col_black, 0, 0, 0, 0xff);
	SET_COLOUR(hud_col_green, 6, 0xae, 6, 0xff);
	SET_COLOUR(hud_col_white, 0xdc, 0xdc, 0xdc, 0xff);
	SET_COLOUR(hud_col_orange, 0xd3, 0x60, 0xe, 0xff);
	SET_COLOUR(overlay_colour_gold, 0xff, 0xf9, 0x87, 0xff);
	SET_COLOUR(hud_col_light_blue, 0x8b, 0xba, 0xca, 0xff);
	SET_COLOUR(hud_col_icon_grey, 0xcc, 0xcc, 0xcc, 0xff);
	SET_COLOUR(hud_col_black_semi_transparent, 0, 0, 0, 0x80);
	SET_COLOUR(hud_col_white_semi_transparent, 0xdc, 0xdc, 0xdc, 0x80);
	hud_numbers_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\numbers\\graphics", 8, 1);
	hud_misc_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\generic\\graphics", 8, 1);
	hud_panels_graphics_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\panel\\graphics", 8, 1);
	hud_attract_texture_graphics = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\attract\\graphics", 32, 1);
	hud_rev_x = 627.0f;
	hud_rev_y_position = 466.0f;
	hud_rev_needle_position_x = 627.0f;
	hud_rev_counter_needle_y_position = 350.0f;
	hud_rev_in_car_x = 190.0f;
	hud_rev_in_car_y = 425.0f;
	hud_rev_counter_needle_in_car_x = 190.0f;
	hud_rev_needle_in_car_y = 491.0f;
	hud_speedometer_x_position = 450.0f;
	hud_speedometer_y_position = 425.0f;
	hud_in_car_speedo_needle_x = 450.0f;
	hud_in_car_speedo_needle_y = 491.0f;
}

// FUNCTION: 0x52b0e0
void deinitialise_hud_system(void)
{
	destroy_texture_graphic_collection(hud_panels_graphics_collection);
	destroy_texture_graphic_collection(hud_misc_collection);
	destroy_texture_graphic_collection(hud_numbers_collection);
	destroy_texture_graphic_collection(hud_attract_texture_graphics);
}

// FUNCTION: 0x52b110
void initialise_hud(void)
{
	int loop;
	int speed_units;
	int game_type;
	char filename[64];
	float screen_width;
	float screen_height;
	float ratio;
	float screen_ratio;

	memset(&hud, 0, sizeof(hud));
	hud.super_start_text[0] = 0;
	hud.super_start_text[1] = 0;
	set_show_hud_flag(1);
	set_show_hud_player_flag(0, 1);
	set_show_hud_player_flag(1, 1);
	hud.attract_mode = get_attract_mode_running();
	game_type = get_gameflow_gameflow_type();
	hud.split_screen = 0;
	if (game_type == 3)
		hud.split_screen = 1;
	hud_screen_x_size = get_screen_width(main_screen);
	hud_pixel_height = get_screen_height(main_screen);
	screen_width = (float)hud_screen_x_size;
	screen_height = (float)hud_pixel_height;
	hud_x_scale = screen_width / 640.0f;
	hud_y_scaling = screen_height / 480.0f;
	hud_one_over_screen_scale_x = 640.0f / screen_width;
	hud_one_over_y_scale = 480.0f / screen_height;
	ratio = 4.0f / 3.0f;
	screen_ratio = screen_width / screen_height;
	hud_screen_ratio_scale = screen_ratio / ratio;
	for (loop = 0; loop < NUMBER_OF_HUD_FONTS; loop++)
	{
		set_font_type(loop);
		hud_font_heights[loop] = get_font_height();
	}
	if (get_driver_profile_screen_mode() == 2)
	{
		hud.widescreen = 1;
		hud_aspect = 1.77777f;
	}
	else
	{
		hud.widescreen = 0;
		hud_aspect = 1.33333f;
	}
	initialise_track_map(0.0f, 0.0f);
	hud.number_of_players = get_gameflow_number_of_players();
	speed_units = get_driver_profile_speed_units();
	set_hud_speed_units(speed_units);
	hud.items = safe_malloc_aligned_memory(hud_system_pool, NUMBER_OF_HUD_ITEMS * sizeof(HUD_ITEM), 0);
	memset(hud.items, 0, NUMBER_OF_HUD_ITEMS * sizeof(HUD_ITEM));
	hud.free_item = hud.items;
	for (loop = 0; loop < NUMBER_OF_HUD_ITEMS - 1; loop++)
		hud.items[loop].succ = &hud.items[loop + 1];
	hud.texts = safe_malloc_aligned_memory(hud_system_pool, NUMBER_OF_HUD_ITEMS * sizeof(HUD_TEXT), 0);
	memset(hud.texts, 0, NUMBER_OF_HUD_ITEMS * sizeof(HUD_TEXT));
	hud.scales = safe_malloc_aligned_memory(hud_system_pool, NUMBER_OF_HUD_ITEMS * sizeof(HUD_SCALE), 0);
	memset(hud.scales, 0, NUMBER_OF_HUD_ITEMS * sizeof(HUD_SCALE));
	for (loop = 0; loop < NUMBER_OF_HUD_ITEMS; loop++)
	{
		hud.items[loop].text = &hud.texts[loop];
		hud.items[loop].scale = &hud.scales[loop];
	}
	if (hud.attract_mode)
		create_hud_graphic(&hud_ford_racing_logo_graphic, "fordrace.psd", hud_attract_texture_graphics);
	else
	{
		for (loop = 0; loop < 10; loop++)
		{
			safe_sprintf(filename, sizeof(filename), "%d", loop);
			create_hud_graphic(&hud_number_graphics[loop], filename, hud_numbers_collection);
		}
		create_hud_graphic(&hud_number_n_graphic, "N", hud_numbers_collection);
		create_hud_graphic(&hud_reverse_texture_graphic, "R", hud_numbers_collection);
		create_hud_graphic(&hud_number_colon_texture_graphic, "colon", hud_numbers_collection);
		create_hud_graphic(&hud_number_slash_graphic, "slash", hud_numbers_collection);
		create_hud_graphic(&hud_dot_texture, "fullstop", hud_numbers_collection);
		create_hud_graphic(&hud_turnaround_graphic, "turnrnd", hud_misc_collection);
		for (loop = 0; loop < 4; loop++)
		{
			safe_sprintf(filename, sizeof(filename), "start%d", loop);
			create_hud_graphic(&hud_start_graphics[loop], filename, hud_misc_collection);
		}
		create_hud_graphic(&hud_icon_air_graphic, "air", hud_misc_collection);
		create_hud_graphic(&hud_slide_icon_texture, "drift", hud_misc_collection);
		create_hud_graphic(&hud_icon_speed_graphic, "speed", hud_misc_collection);
		create_hud_graphic(&overlay_wheelspin_graphic, "wspin", hud_misc_collection);
		create_hud_graphic(&hud_tcs_icon_graphic, "tcs", hud_misc_collection);
		create_hud_graphic(&hud_antilock_brakes_graphic, "abs", hud_misc_collection);
		create_hud_graphic(&hud_bonus_graphics[0], "minus1", hud_misc_collection);
		create_hud_graphic(&hud_bonus_graphics[1], "plus1", hud_misc_collection);
		create_hud_graphic(&hud_laps_panel_graphic, "panlap", hud_panels_graphics_collection);
		create_hud_graphic(&hud_boost_bits_graphic, "boostbit", hud_panels_graphics_collection);
		create_hud_graphic(&hud_time_panel_graphic, "pantime", hud_panels_graphics_collection);
		create_hud_graphic(&hud_clip_graphic, "panclip", hud_panels_graphics_collection);
		create_hud_graphic(&hud_bonus_background_graphic, "bonpan", hud_panels_graphics_collection);
		create_hud_graphic(&hud_boost_panel_graphic, "panbst", hud_panels_graphics_collection);
		create_hud_graphic(&hud_boost_panel_2_graphic, "panbst2", hud_panels_graphics_collection);
		create_hud_graphic(&hud_timer_background_texture_graphic, "pantimer", hud_panels_graphics_collection);
		create_hud_graphic(&hud_target_background_texture_graphic, "pantarg", hud_panels_graphics_collection);
		create_hud_graphic(&hud_panel_power_over_texture_graphic, "powover", hud_panels_graphics_collection);
		create_hud_graphic(&hud_position_panel_graphic, "panpos", hud_panels_graphics_collection);
		create_hud_graphic(&hud_message_background_graphic, "colpan", hud_panels_graphics_collection);
		if (hud.split_screen)
		{
			hud_split_screen_rev_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\revm\\graphics", 8, 1);
			create_hud_graphic(&hud_needles_texture_graphic, "needlem", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_rev_dial_out_car_texture_graphic, "spdm", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_main_rev_counter_4000_graphic, "spdmn4", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_rev_out_car_6000_graphic, "spdmn6", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_rev_7000_texture_graphic, "spdmn7", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_rev_8000_graphic, "spdmn8", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_rev_dial_9000_rpm_texture_graphic, "spdmn9", hud_split_screen_rev_collection);
			create_hud_graphic(&hud_rev_10000_graphic, "spdmn10", hud_split_screen_rev_collection);
		}
		else
		{
			if (speed_units == SPEED_UNITS_KPH)
			{
				hud_kph_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\kph\\graphics", 8, 1);
				for (loop = 0; loop < NUMBER_OF_HUD_SPEEDOS; loop++)
					create_hud_graphic(&hud_speedo_graphics[loop], hud_speedos[loop].kph_filename, hud_kph_collection);
			}
			else
			{
				hud_mph_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\mph\\graphics", 8, 1);
				for (loop = 0; loop < NUMBER_OF_HUD_SPEEDOS; loop++)
					create_hud_graphic(&hud_speedo_graphics[loop], hud_speedos[loop].mph_filename, hud_mph_collection);
			}
			hud_rev_collection = create_texture_graphic_collection(hud_system_pool, "graphics\\hud\\rev\\graphics", 8, 1);
			create_hud_graphic(&hud_needles_texture_graphic, "needle", hud_rev_collection);
			create_hud_graphic(&hud_speedo_graphic, "spd", hud_rev_collection);
			create_hud_graphic(&hud_rev_dial_out_car_texture_graphic, "revc", hud_rev_collection);
			create_hud_graphic(&hud_main_rev_counter_4000_graphic, "revcn4", hud_rev_collection);
			create_hud_graphic(&hud_rev_out_car_6000_graphic, "revcn6", hud_rev_collection);
			create_hud_graphic(&hud_rev_7000_texture_graphic, "revcn7", hud_rev_collection);
			create_hud_graphic(&hud_rev_8000_graphic, "revcn8", hud_rev_collection);
			create_hud_graphic(&hud_rev_dial_9000_rpm_texture_graphic, "revcn9", hud_rev_collection);
			create_hud_graphic(&hud_rev_10000_graphic, "revcn10", hud_rev_collection);
			create_hud_graphic(&hud_in_car_rev_counter_graphic, "revb", hud_rev_collection);
			create_hud_graphic(&hud_in_car_rev_4000_graphic, "revbn4", hud_rev_collection);
			create_hud_graphic(&hud_in_car_rev_6000_graphic, "revbn6", hud_rev_collection);
			create_hud_graphic(&hud_in_car_rev_7000_graphic, "revbn7", hud_rev_collection);
			create_hud_graphic(&hud_rev_in_car_8000_graphic, "revbn8", hud_rev_collection);
			create_hud_graphic(&hud_in_car_rev_9000_graphic, "revbn9", hud_rev_collection);
			create_hud_graphic(&hud_in_car_rev_10000_graphic, "revbn10", hud_rev_collection);
		}
	}
}

// FUNCTION: 0x52b8e0
void reset_hud(void)
{
	int loop;

	clear_hud_text_items(hud.text_items);
	memset(hud.items, 0, NUMBER_OF_HUD_ITEMS * sizeof(HUD_ITEM));
	hud.free_item = hud.items;
	for (loop = 0; loop < NUMBER_OF_HUD_ITEMS - 1; loop++)
		hud.items[loop].succ = &hud.items[loop + 1];
	memset(hud.texts, 0, NUMBER_OF_HUD_ITEMS * sizeof(HUD_TEXT));
	memset(hud.scales, 0, NUMBER_OF_HUD_ITEMS * sizeof(HUD_SCALE));
	for (loop = 0; loop < NUMBER_OF_HUD_ITEMS; loop++)
	{
		hud.items[loop].text = &hud.texts[loop];
		hud.items[loop].scale = &hud.scales[loop];
	}
	hud.text_list = NULL;
	hud.graphic_list = NULL;
	hud.super_start_text[0] = 0;
	hud.super_start_text[1] = 0;
	set_show_hud_flag(1);
	set_show_hud_player_flag(0, 1);
	set_show_hud_player_flag(1, 1);
}

#define DESTROY_HUD_GRAPHIC(x) \
	if ((x).graphic) \
	{ \
		destroy_texture_graphic((x).graphic); \
		(x).graphic = NULL; \
	}

#define DESTROY_HUD_COLLECTION(collection) \
	if (collection) \
	{ \
		destroy_texture_graphic_collection(collection); \
		(collection) = NULL; \
	}

// FUNCTION: 0x52b9d0
void deinitialise_hud(void)
{
	int loop;

	deinitialise_track_map();
	safe_free(hud_system_pool, hud.items);
	safe_free(hud_system_pool, hud.texts);
	safe_free(hud_system_pool, hud.scales);
	hud.text_list = NULL;
	hud.graphic_list = NULL;
	DESTROY_HUD_GRAPHIC(hud_number_colon_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_number_slash_graphic);
	DESTROY_HUD_GRAPHIC(hud_needles_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_ford_racing_logo_graphic);
	DESTROY_HUD_GRAPHIC(hud_number_n_graphic);
	DESTROY_HUD_GRAPHIC(hud_reverse_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_dot_texture);
	for (loop = 0; loop < 4; loop++)
		DESTROY_HUD_GRAPHIC(hud_start_graphics[loop]);
	DESTROY_HUD_GRAPHIC(hud_boost_bits_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_dial_out_car_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_laps_panel_graphic);
	DESTROY_HUD_GRAPHIC(hud_turnaround_graphic);
	DESTROY_HUD_GRAPHIC(hud_icon_air_graphic);
	DESTROY_HUD_GRAPHIC(hud_slide_icon_texture);
	DESTROY_HUD_GRAPHIC(hud_icon_speed_graphic);
	DESTROY_HUD_GRAPHIC(overlay_wheelspin_graphic);
	DESTROY_HUD_GRAPHIC(hud_tcs_icon_graphic);
	DESTROY_HUD_GRAPHIC(hud_antilock_brakes_graphic);
	DESTROY_HUD_GRAPHIC(hud_bonus_graphics[0]);
	DESTROY_HUD_GRAPHIC(hud_bonus_graphics[1]);
	DESTROY_HUD_GRAPHIC(hud_in_car_rev_counter_graphic);
	DESTROY_HUD_GRAPHIC(hud_clip_graphic);
	DESTROY_HUD_GRAPHIC(hud_time_panel_graphic);
	DESTROY_HUD_GRAPHIC(hud_boost_panel_graphic);
	DESTROY_HUD_GRAPHIC(hud_boost_panel_2_graphic);
	DESTROY_HUD_GRAPHIC(hud_timer_background_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_bonus_background_graphic);
	DESTROY_HUD_GRAPHIC(hud_target_background_texture_graphic);
	for (loop = 0; loop < 10; loop++)
		DESTROY_HUD_GRAPHIC(hud_number_graphics[loop]);
	DESTROY_HUD_GRAPHIC(hud_speedo_graphic);
	for (loop = 0; loop < NUMBER_OF_HUD_SPEEDOS; loop++)
		DESTROY_HUD_GRAPHIC(hud_speedo_graphics[loop]);
	DESTROY_HUD_GRAPHIC(hud_panel_power_over_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_position_panel_graphic);
	DESTROY_HUD_GRAPHIC(hud_message_background_graphic);
	DESTROY_HUD_GRAPHIC(hud_main_rev_counter_4000_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_out_car_6000_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_7000_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_8000_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_dial_9000_rpm_texture_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_10000_graphic);
	DESTROY_HUD_GRAPHIC(hud_in_car_rev_4000_graphic);
	DESTROY_HUD_GRAPHIC(hud_in_car_rev_6000_graphic);
	DESTROY_HUD_GRAPHIC(hud_in_car_rev_7000_graphic);
	DESTROY_HUD_GRAPHIC(hud_rev_in_car_8000_graphic);
	DESTROY_HUD_GRAPHIC(hud_in_car_rev_9000_graphic);
	DESTROY_HUD_GRAPHIC(hud_in_car_rev_10000_graphic);
	DESTROY_HUD_COLLECTION(hud_mph_collection);
	DESTROY_HUD_COLLECTION(hud_kph_collection);
	DESTROY_HUD_COLLECTION(hud_rev_collection);
	DESTROY_HUD_COLLECTION(hud_split_screen_rev_collection);
}

// FUNCTION: 0x52bf40
void update_hud(void)
{
	update_hud_items();
}

// FUNCTION: 0x52bf50
void draw_hud(void)
{
	int replay_mode = get_replay_mode();

	if ((!hud.show && !hud.attract_mode) || replay_mode == 3)
	{
		set_current_hud_layout(0);
		clear_hud_text_items(hud.text_items);
		hud_draw_items(0);
	}
	else
	{
		ENTITY *session_en;
		ENTITY *director_en;

		set_hud_aspect_multiplier();
		session_en = get_session_entity();
		if (!session_en)
			return;
		director_en = fn_get_entity_first_child[session_en->type][LIST_TYPE_DIRECTOR](session_en, LIST_TYPE_DIRECTOR);
		while (director_en)
		{
			int player;
			HUD_LAYOUT *layout;
			ENTITY *car_en;

			if (hud.attract_mode)
			{
				hud_draw_attract_mode();
				hud_draw_text_items(hud.text_items, hud.number_of_text_items);
				director_en = fn_get_entity_child_succ[director_en->type][LIST_TYPE_DIRECTOR](director_en, LIST_TYPE_DIRECTOR);
				continue;
			}
			player = ((DIRECTOR_ENTITY *)director_en->data)->player_index;
			if (!hud.show_player[player])
			{
				director_en = fn_get_entity_child_succ[director_en->type][LIST_TYPE_DIRECTOR](director_en, LIST_TYPE_DIRECTOR);
				continue;
			}
			layout = get_hud_layout(hud.split_screen, hud.widescreen, player);
			set_hud_items_layout(layout);
			car_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT](director_en, LIST_TYPE_DIRECTOR_ACTIVE_SUBJECT);
			if (car_en && car_en->type == ENTITY_TYPE_CAR)
			{
				CAR_ENTITY *raw = car_en->data;
				CAR_DATABASE *car = (CAR_DATABASE *)raw->car_data;
				DATABASE_ENGINE *engine = car->engine;
				CAR_MODEL *car_model = (CAR_MODEL *)raw->car_model;
				ENTITY *camera_en = fn_get_entity_first_child[director_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](director_en,
					LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
				int camera_type = ((CAMERA_ENTITY *)camera_en->data)->group;

				if (camera_type == 7)
				{
					director_en = fn_get_entity_child_succ[director_en->type][LIST_TYPE_DIRECTOR](director_en, LIST_TYPE_DIRECTOR);
					continue;
				}
				if (camera_type == 9)
				{
					camera_en = fn_get_entity_child_succ[camera_en->type][LIST_TYPE_DIRECTOR_CAMERA_ACTIVE](camera_en,
						LIST_TYPE_DIRECTOR_CAMERA_ACTIVE);
					camera_type = ((CAMERA_ENTITY *)camera_en->data)->group;
				}
				set_hud_track_map_position(player, camera_type);
				update_hud_super_start_text(player);
				if (!hud.split_screen)
				{
					if (camera_type == 2 || camera_type == 3)
						hud_draw_dials_out_car(car_en, car_model, engine);
					else if (camera_type == 1)
						hud_draw_dials_in_car(car_en, car_model, car, engine);
				}
				else if (camera_type == 1 || camera_type == 2 || camera_type == 3)
					hud_draw_dials_split_screen(car_en, car_model, engine, layout);
				if (camera_type == 1 || camera_type == 2 || camera_type == 3)
				{
					hud_draw_wrong_way(layout->wrong_way_x, layout->wrong_way_y, car_en, &hud_turnaround_graphic);
					hud_draw_track_map(car_en);
					if (!hud.split_screen)
						hud_draw_car_tricks(car_model, layout->drift_x, layout->drift_y, layout->air_x, layout->air_y, layout->wheel_spin_x, layout->wheel_spin_y);
					if (hud.gameplay_function)
						hud.gameplay_function(car_en, player);
					hud_draw_text_items(hud.text_items, hud.number_of_text_items);
				}
				else
					clear_hud_text_items(hud.text_items);
			}
			director_en = fn_get_entity_child_succ[director_en->type][LIST_TYPE_DIRECTOR](director_en, LIST_TYPE_DIRECTOR);
		}
		hud_draw_items(1);
	}
}

// FUNCTION: 0x52c210
void hud_draw_dials_out_car(ENTITY *car_en, CAR_MODEL *car_model, DATABASE_ENGINE *engine)
{
	int speed_value;
	float speed;
	HUD_GRAPHIC *graphic;
	float maximum_rpm;
	wchar_t buffer[32];

	hud_draw_formatted_texture_graphic(hud_rev_x, hud_rev_y_position, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_BOTTOM_RIGHT, &hud_rev_dial_out_car_texture_graphic, &hud_col_white, 1);
	get_hud_rev_counter_graphic_out_car(&graphic, &maximum_rpm, engine->maximum_rpm);
	hud_draw_formatted_texture_graphic(hud_rev_x, hud_rev_y_position, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_BOTTOM_RIGHT, graphic, &hud_col_white, 1);
	hud_draw_needle(hud_rev_needle_position_x, hud_rev_counter_needle_y_position, car_model->flywheel_rpm, engine->maximum_rpm, 0.24f, 0.68f, &hud_needles_texture_graphic);
	speed = ((CAR_ENTITY *)car_en->data)->speed;
	speed = hud.speed_function(speed);
	float_to_int(speed, &speed_value);
	safe_swprintf(buffer, 32, L"D%3d", speed_value);
	if (hud.widescreen)
	{
		add_hud_text_item(589.0f, 365.0f, buffer, &hud_col_light_blue, 1, 0, HUD_JUSTIFICATION_CENTRE, 1);
		hud_draw_gear(589.0f, 341.0f, car_model->gear);
	}
	else
	{
		add_hud_text_item(576.0f, 365.0f, buffer, &hud_col_light_blue, 1, 0, HUD_JUSTIFICATION_CENTRE, 1);
		hud_draw_gear(576.0f, 341.0f, car_model->gear);
	}
}

// FUNCTION: 0x52c360
void hud_draw_dials_in_car(ENTITY *car_en, CAR_MODEL *car_model, CAR_DATABASE *car, DATABASE_ENGINE *engine)
{
	HUD_GRAPHIC *graphic;
	float speed;
	int speed_value;
	float maximum_value;
	wchar_t buffer[32];

	hud_draw_formatted_texture_graphic(hud_rev_in_car_x, hud_rev_in_car_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE, &hud_in_car_rev_counter_graphic,
		&hud_col_white, 1);
	get_hud_rev_counter_graphic_in_car(&graphic, &maximum_value, engine->maximum_rpm);
	hud_draw_formatted_texture_graphic(hud_rev_in_car_x, hud_rev_in_car_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE, graphic, &hud_col_white, 1);
	hud_draw_needle(hud_rev_counter_needle_in_car_x, hud_rev_needle_in_car_y, car_model->flywheel_rpm, engine->maximum_rpm, 0.66f, 0.67f, &hud_needles_texture_graphic);
	hud_draw_formatted_texture_graphic(hud_speedometer_x_position, hud_speedometer_y_position, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE, &hud_speedo_graphic,
		&hud_col_white, 1);
	get_hud_speedo_graphic(&graphic, &maximum_value, car);
	hud_draw_formatted_texture_graphic(hud_speedometer_x_position, hud_speedometer_y_position, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE, graphic, &hud_col_white, 1);
	speed = ((CAR_ENTITY *)car_en->data)->speed;
	speed = hud.speed_function(speed);
	hud_draw_needle(hud_in_car_speedo_needle_x, hud_in_car_speedo_needle_y, speed, maximum_value, 0.66f, 0.67f, &hud_needles_texture_graphic);
	hud_draw_gear(190.0f, 432.0f, car_model->gear);
	float_to_int(speed, &speed_value);
	safe_swprintf(buffer, 32, L"D%3d", speed_value);
	add_hud_text_item(450.0f, 432.0f, buffer, &hud_col_light_blue, 1, 0, HUD_JUSTIFICATION_CENTRE, 1);
}

// FUNCTION: 0x52c4f0
void hud_draw_dials_split_screen(ENTITY *car_en, CAR_MODEL *car_model, DATABASE_ENGINE *engine, HUD_LAYOUT *layout)
{
	int speed_value;
	float speed;
	HUD_GRAPHIC *graphic;
	float maximum_rpm;
	wchar_t buffer[32];

	hud_draw_formatted_texture_graphic(layout->dial_x, layout->dial_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_BOTTOM_RIGHT, &hud_rev_dial_out_car_texture_graphic, &hud_col_white, 1);
	get_hud_rev_counter_graphic_out_car(&graphic, &maximum_rpm, engine->maximum_rpm);
	hud_draw_formatted_texture_graphic(layout->dial_x, layout->dial_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_BOTTOM_RIGHT, graphic, &hud_col_white, 1);
	hud_draw_needle(layout->needle_x, layout->needle_y, car_model->flywheel_rpm, engine->maximum_rpm, 0.715f, 0.281f, &hud_needles_texture_graphic);
	hud_draw_gear(layout->gear_x, layout->gear_y, car_model->gear);
	speed = ((CAR_ENTITY *)car_en->data)->speed;
	speed = hud.speed_function(speed);
	float_to_int(speed, &speed_value);
	safe_swprintf(buffer, 32, L"D%3d", speed_value);
	add_hud_text_item(layout->speed_x, layout->speed_y, buffer, &hud_col_light_blue, 1, 0, HUD_JUSTIFICATION_CENTRE, 1);
}

// FUNCTION: 0x52c600
void hud_draw_attract_mode(void)
{
	hud_draw_formatted_texture_graphic(32.0f, 32.0f, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT, &hud_ford_racing_logo_graphic, &hud_col_white, 0);
	add_hud_text_item(608.0f, 45.0f, get_text(0x187), &hud_col_white, 1, 0, HUD_JUSTIFICATION_TOP_RIGHT, 0);
	add_hud_text_item(320.0f, 440.0f, get_text(0x245), &hud_col_white, 1, 0, HUD_JUSTIFICATION_BOTTOM_CENTRE, 0);
}

// FUNCTION: 0x52c680
void set_hud_aspect_multiplier(void)
{
	if (get_driver_profile_screen_mode() == 2)
		hud_x_multiplier = 0.75f;
	else
		hud_x_multiplier = 1.0f;
}

// FUNCTION: 0x52c6a0
void set_hud_track_map_position(int player, int camera_type)
{
	if (camera_type != hud.camera_type[player])
	{
		switch (camera_type)
		{
			case 1:
				set_track_map_position(85.0f, 310.0f);
				break;
			case 2:
			case 3:
				set_track_map_position(85.0f, 390.0f);
				break;
			default:
				return;
		}
		hud.camera_type[player] = camera_type;
	}
}

// FUNCTION: 0x52c700
void draw_paused_hud(void)
{
	hud_draw_items(0);
}

#define SET_HUD_GRAPHIC_SIZE(graphic) \
{ \
	int width; \
	int height; \
	\
	get_texture_graphic_source_dimensions((graphic)->graphic, &width, &height); \
	(graphic)->width = (float)width; \
	(graphic)->height = (float)height; \
	(graphic)->half_width = (graphic)->width * 0.5f; \
	(graphic)->half_height = (graphic)->height * 0.5f; \
	(graphic)->virtual_width = (graphic)->width / hud_x_scale; \
	(graphic)->virtual_height = (graphic)->height / hud_y_scaling; \
}

// FUNCTION: 0x52c710
void create_hud_graphic(HUD_GRAPHIC *graphic, char *filename, void *collection)
{
	graphic->graphic = create_texture_graphic_from_collection(hud_system_pool, collection, filename);
	if (!graphic->graphic)
	{
#line 1912 "\fr3\source\overlay\hud.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Failed to create texture graphic %s", filename);
	}
	SET_HUD_GRAPHIC_SIZE(graphic);
}

// FUNCTION: 0x52c7b0
int create_hud_graphic_from_ui(HUD_GRAPHIC *graphic, char *filename)
{
	int index = get_texture_graphic_enum_from_filename(filename);
	void **graphics = get_ui_system_texture_graphic_array();

	if (!graphics)
		return 0;
	graphic->graphic = graphics[index];
	SET_HUD_GRAPHIC_SIZE(graphic);
	return 1;
}

// FUNCTION: 0x52c840
void add_hud_text_item(float x, float y, wchar_t *text, RGB_COLOUR *colour, int font, int render_mode, int justification, int numerals)
{
	hud.text_items[hud.number_of_text_items].numerals = numerals;
	hud.text_items[hud.number_of_text_items].x = x;
	hud.text_items[hud.number_of_text_items].y = y;
	safe_wcscpy(hud.text_items[hud.number_of_text_items].text, 64, text);
	hud.text_items[hud.number_of_text_items].colour = *colour;
	hud.text_items[hud.number_of_text_items].font = font;
	hud.text_items[hud.number_of_text_items].render_mode = render_mode;
	hud.text_items[hud.number_of_text_items].justification = justification;
	hud.number_of_text_items++;
}

// FUNCTION: 0x52c960
void hud_draw_text_items(HUD_TEXT_ITEM *items, int count)
{
	int loop;

	for (loop = 0; loop < count; loop++)
	{
		if (items[loop].numerals)
			hud_draw_numeral_text_item(&items[loop]);
		else
			hud_draw_text_item(&items[loop], items[loop].colour, items[loop].render_mode);
	}
	hud.number_of_text_items = 0;
}

// FUNCTION: 0x52c9b0
void clear_hud_text_items(HUD_TEXT_ITEM *items)
{
	hud.number_of_text_items = 0;
}

// FUNCTION: 0x52c9e0
void hud_draw_text_item(HUD_TEXT_ITEM *item, RGB_COLOUR colour, int render_mode)
{
	float x;
	float y;
	float draw_x;
	float draw_y;

	set_font_type(item->font);
	set_font_colour(colour);
	x = item->x * hud_x_scale + 0.5f;
	y = item->y * hud_y_scaling + 0.5f;
	draw_x = 0.0f;
	draw_y = 0.0f;
	switch (item->justification)
	{
		case HUD_JUSTIFICATION_BOTTOM_CENTRE:
			draw_x = x - get_font_string_length(item->text) * 0.5f;
			draw_y = y - get_font_height();
			break;
		case HUD_JUSTIFICATION_BOTTOM_LEFT:
			draw_x = x;
			draw_y = y - get_font_height();
			break;
		case HUD_JUSTIFICATION_BOTTOM_RIGHT:
			draw_x = x - get_font_string_length(item->text);
			draw_y = y - get_font_height();
			break;
		case HUD_JUSTIFICATION_CENTRE:
			draw_x = x - get_font_string_length(item->text) * 0.5f;
			draw_y = y - get_font_height() * 0.5f;
			break;
		case HUD_JUSTIFICATION_CENTRE_LEFT:
			draw_x = x;
			draw_y = y - get_font_height() * 0.5f;
			break;
		case HUD_JUSTIFICATION_CENTRE_RIGHT:
			draw_x = x - get_font_string_length(item->text);
			draw_y = y - get_font_height() * 0.5f;
			break;
		case HUD_JUSTIFICATION_TOP_CENTRE:
			draw_x = x - get_font_string_length(item->text) * 0.5f;
			draw_y = y;
			break;
		case HUD_JUSTIFICATION_TOP_LEFT:
			draw_x = x;
			draw_y = y;
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT:
			draw_x = x - get_font_string_length(item->text);
			draw_y = y;
			break;
		default:
#line 2170 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("hud_draw_text_item (): Invalid hud justification type");
			break;
	}
	draw_text(item->text, draw_x, draw_y, render_mode);
}

/* source uncertain: the order of the locals was searched, and whether the index of a 28-byte HUD_GRAPHIC is a shift depends on the headers included */
// FUNCTION: 0x52cb70
void hud_draw_numeral_text_item(HUD_TEXT_ITEM *item)
{
	wchar_t number[2];
	wchar_t character;
	float draw_y;
	float width;
	float height;
	float x;
	float y;
	float draw_x;
	float scale;
	int loop;
	HUD_GRAPHIC *graphic;
	RGB_COLOUR colour;

	colour = hud_col_white;
	height = 0.0f;
	width = 0.0f;
	scale = NUMERAL_SCALE;
	for (loop = 0, character = item->text[0]; character; character = item->text[++loop])
	{
		graphic = NULL;

		if (iswdigit(character))
		{
			number[0] = character;
			number[1] = L'\n';
			graphic = &hud_number_graphics[_wtol(number)];
		}
		else if (character == L' ')
			graphic = &hud_number_graphics[0];
		else if (character == L'/')
			graphic = &hud_number_slash_graphic;
		else if (character == L'.')
			graphic = &hud_dot_texture;
		else if (character == L':')
			graphic = &hud_number_colon_texture_graphic;
		else if (character == L'>')
			scale = 1.0f;
		else if (character == L'<')
			scale = NUMERAL_SCALE;
		else if (character == L'R')
			graphic = &hud_reverse_texture_graphic;
		else if (character == L'N')
			graphic = &hud_number_n_graphic;
		else if (character == L'D')
			colour = hud_col_light_blue;
		else if (character == L'L')
			colour = hud_col_white;
		else if (character == L'X')
			colour = hud_col_red;
		else if (character == L'G')
			colour = hud_col_green;
		else
		{
#line 2347 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown character %c while trying to draw graphical numerals", character);
		}
		if (graphic)
		{
			width += (graphic->width * hud_one_over_screen_scale_x * scale - 2.0f) * hud_x_multiplier;
			if (graphic->height > height)
				height = graphic->height * hud_one_over_y_scale;
		}
	}
	x = item->x;
	y = item->y;
	draw_x = 0.0f;
	draw_y = 0.0f;
	switch (item->justification)
	{
		case HUD_JUSTIFICATION_BOTTOM_CENTRE:
			draw_x = x - width * 0.5f;
			draw_y = y - height;
			break;
		case HUD_JUSTIFICATION_BOTTOM_LEFT:
			draw_x = x;
			draw_y = y - height;
			break;
		case HUD_JUSTIFICATION_BOTTOM_RIGHT:
			draw_x = x - width;
			draw_y = y - height;
			break;
		case HUD_JUSTIFICATION_CENTRE:
			draw_x = x - width * 0.5f;
			draw_y = y - height * 0.5f;
			break;
		case HUD_JUSTIFICATION_CENTRE_LEFT:
			draw_x = x;
			draw_y = y - height * 0.5f;
			break;
		case HUD_JUSTIFICATION_CENTRE_RIGHT:
			draw_x = x - width;
			draw_y = y - height * 0.5f;
			break;
		case HUD_JUSTIFICATION_TOP_CENTRE:
			draw_x = x - width * 0.5f;
			draw_y = y;
			break;
		case HUD_JUSTIFICATION_TOP_LEFT:
			draw_x = x;
			draw_y = y;
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT:
			draw_x = x - width;
			draw_y = y;
			break;
		default:
#line 2455 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid hud justification type");
			break;
	}
	number[1] = L'\n';
	scale = NUMERAL_SCALE;
	colour = hud_col_white;
	for (loop = 0, character = item->text[0]; character; character = item->text[++loop])
	{
		graphic = NULL;

		if (iswdigit(character))
		{
			number[0] = character;
			number[1] = L'\n';
			graphic = &hud_number_graphics[_wtol(number)];
		}
		else if (character == L' ')
			graphic = &hud_number_graphics[0];
		else if (character == L'/')
			graphic = &hud_number_slash_graphic;
		else if (character == L'.')
			graphic = &hud_dot_texture;
		else if (character == L':')
			graphic = &hud_number_colon_texture_graphic;
		else if (character == L'>')
			scale = 1.0f;
		else if (character == L'<')
			scale = NUMERAL_SCALE;
		else if (character == L'R')
			graphic = &hud_reverse_texture_graphic;
		else if (character == L'N')
			graphic = &hud_number_n_graphic;
		else if (character == L'D')
			colour = hud_col_light_blue;
		else if (character == L'L')
			colour = hud_col_white;
		else if (character == L'X')
			colour = hud_col_red;
		else if (character == L'G')
			colour = hud_col_green;
		else
		{
#line 2599 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown character %c while trying to draw graphical numerals", character);
		}
		if (graphic)
		{
			hud_draw_formatted_texture_graphic(draw_x, draw_y, 0.0f, HUD_SCALE_X | HUD_SCALE_Y, scale, scale, HUD_JUSTIFICATION_TOP_LEFT, graphic, &colour, 1);
			draw_x += (graphic->width * hud_one_over_screen_scale_x * scale - 2.0f) * hud_x_multiplier;
		}
	}
}

// FUNCTION: 0x52cff0
HUD_ITEM *add_hud_text(float x, float y, wchar_t *text, int font, RGB_COLOUR colour, int justification, float time)
{
	HUD_ITEM *item = add_hud_item(&hud.text_list, x, y, colour, justification, time);

	set_hud_item_text(item, text, font);
	return item;
}

// FUNCTION: 0x52d030
HUD_ITEM *add_hud_graphic(float x, float y, HUD_GRAPHIC *graphic, RGB_COLOUR colour, int justification, float time)
{
	HUD_ITEM *item = add_hud_item(&hud.graphic_list, x, y, colour, justification, time);

	set_hud_item_graphic(item, graphic);
	return item;
}

// FUNCTION: 0x52d070
HUD_ITEM *add_hud_item(HUD_ITEM **list, float x, float y, RGB_COLOUR colour, int justification, float time)
{
	HUD_ITEM *item = get_free_hud_item();

	item->is_graphic = 0;
	item->moving = 0;
	item->flashing = 0;
	item->rotating = 0;
	item->has_background = 0;
	item->next_item = NULL;
	item->finished_function = NULL;
	item->sound_effect = 0;
	item->speech = 0;
	item->draw_always = 0;
	item->fade_in = 1;
	item->fade_out = 1;
	item->is_text = 0;
	item->text->render_mode = 0;
	item->scaling = 0;
	item->scale->flags = 0;
	item->scale->y_change = 0.0f;
	item->scale->y = 1.0f;
	item->scale->x_change = 0.0f;
	item->scale->x = 1.0f;
	item->widescreen = 1;
	item->x = x;
	item->y = y;
	item->time = time;
	item->time_length = time;
	item->justification = justification;
	item->colour = colour;
	item->succ = *list;
	*list = item;
	return item;
}

// FUNCTION: 0x52d130
HUD_ITEM *add_next_hud_item(HUD_ITEM *item, float time)
{
	HUD_ITEM *next_item = get_free_hud_item();
	HUD_ITEM *last_item;

	next_item->scaling = 0;
	next_item->moving = 0;
	next_item->flashing = 0;
	next_item->rotating = 0;
	next_item->sound_effect = 0;
	next_item->speech = 0;
	next_item->succ = NULL;
	next_item->next_item = NULL;
	next_item->finished_function = NULL;
	if (item->is_text)
	{
		next_item->is_text = 1;
		next_item->text->font = item->text->font;
		{
			int render_mode = item->text->render_mode;
			next_item->text->render_mode = render_mode;
		}
		safe_wcscpy(next_item->text->text, 64, item->text->text);
	}
	else
		next_item->is_text = 0;
	if (item->is_graphic)
	{
		next_item->is_graphic = 1;
		next_item->graphic = item->graphic;
	}
	else
		next_item->is_graphic = 0;
	next_item->scale->flags = 0;
	next_item->scale->y_change = 0.0f;
	next_item->scale->y = 1.0f;
	next_item->scale->x_change = 0.0f;
	next_item->scale->x = 1.0f;
	next_item->fade_in = item->fade_in;
	next_item->fade_out = item->fade_out;
	next_item->has_background = item->has_background;
	next_item->draw_always = item->draw_always;
	next_item->widescreen = item->widescreen;
	next_item->x = item->x;
	next_item->y = item->y;
	next_item->time = time;
	next_item->time_length = time;
	next_item->justification = item->justification;
	next_item->colour = item->colour;
	last_item = item->next_item;
	if (!last_item)
		item->next_item = next_item;
	else
	{
		while (last_item)
		{
			if (last_item->next_item == NULL)
			{
				last_item->next_item = next_item;
				return next_item;
			}
			last_item = last_item->next_item;
		}
	}
	return next_item;
}

// FUNCTION: 0x52d270
void set_hud_item_text(HUD_ITEM *item, wchar_t *text, int font)
{
	item->is_text = 1;
	item->text->font = font;
	safe_wcscpy(item->text->text, 64, text);
}

// FUNCTION: 0x52d290
void set_hud_item_graphic(HUD_ITEM *item, HUD_GRAPHIC *graphic)
{
	item->is_graphic = 1;
	item->graphic = graphic;
}

// FUNCTION: 0x52d2a0
void set_hud_item_position(HUD_ITEM *item, float x, float y)
{
	item->x = x;
	item->y = y;
}

// FUNCTION: 0x52d2c0
void set_hud_item_sound_effect(HUD_ITEM *item, int sound_effect)
{
	item->sound_effect = sound_effect;
}

// FUNCTION: 0x52d2d0
void set_hud_item_speech(HUD_ITEM *item, int speech, int always)
{
	item->speech = speech;
	item->always_speak = always;
}

// FUNCTION: 0x52d2e0
void set_hud_item_finished_function(HUD_ITEM *item, void (*function)(void))
{
	item->finished_function = function;
}

// FUNCTION: 0x52d2f0
void set_hud_item_start_offset(HUD_ITEM *item, float x, float y)
{
	item->moving = 1;
	item->x_offset = x;
	item->y_offset = y;
}

// FUNCTION: 0x52d310
void set_hud_item_movement(HUD_ITEM *item, float x, float y)
{
	item->moving = 1;
	item->x += x;
	item->x_offset = -x;
	item->y += y;
	item->y_offset = -y;
}

// FUNCTION: 0x52d350
void set_hud_item_fade(HUD_ITEM *item, int fade_in, int fade_out)
{
	item->fade_in = fade_in;
	item->fade_out = fade_out;
}

// FUNCTION: 0x52d360
void set_hud_item_flash_colours(HUD_ITEM *item, RGB_COLOUR colour1, RGB_COLOUR colour2)
{
	item->flashing = 1;
	item->flash_colour1 = colour1;
	item->flash_colour2 = colour2;
}

// FUNCTION: 0x52d370
void set_hud_item_scale(HUD_ITEM *item, int flags, float scale, float change)
{
	item->scaling = 1;
	item->scale->flags = item->scale->flags | flags;
	if (flags & HUD_SCALE_X)
	{
		item->scale->x = scale;
		item->scale->x_change = change;
	}
	if (flags & HUD_SCALE_Y)
	{
		item->scale->y = scale;
		item->scale->y_change = change;
	}
}

// FUNCTION: 0x52d3d0
void set_hud_item_rotation(HUD_ITEM *item, float angle, float change)
{
	item->rotating = 1;
	item->angle = angle;
	item->angle_change = change;
}

// FUNCTION: 0x52d3f0
void set_hud_item_widescreen(HUD_ITEM *item, int widescreen)
{
	item->widescreen = widescreen;
}

// FUNCTION: 0x52d400
void set_hud_item_render_mode(HUD_ITEM *item, int render_mode)
{
	item->text->render_mode = render_mode;
}

// FUNCTION: 0x52d410
void set_hud_item_draw_always(HUD_ITEM *item, int draw_always)
{
	item->draw_always = draw_always;
}

// FUNCTION: 0x52d420
void set_hud_item_background(HUD_ITEM *item, int has_background)
{
	item->has_background = has_background;
}

// FUNCTION: 0x52d430
HUD_ITEM *get_free_hud_item(void)
{
	HUD_ITEM *item = hud.free_item;

	hud.free_item = item->succ;
	return item;
}

// FUNCTION: 0x52d450
void update_hud_items(void)
{
	HUD_ITEM **lists[2];
	int loop;
	HUD_ITEM *pred = NULL;
	HUD_ITEM *next_items = NULL;

	lists[0] = &hud.graphic_list;
	lists[1] = &hud.text_list;
	for (loop = 0; loop < 2; loop++)
	{
		HUD_ITEM *item = *lists[loop];

		while (item)
		{
			HUD_ITEM *this_item = item;

			item->time -= game_delta_time;
			item = item->succ;
			if (this_item->time <= 0.0f)
			{
				if (this_item->finished_function)
					this_item->finished_function();
				{
					HUD_ITEM *next_item = this_item->next_item;

					if (next_item)
					{
						next_item->succ = next_items;
						next_items = next_item;
					}
				}
				if (!pred)
					*lists[loop] = this_item->succ;
				else
					pred->succ = this_item->succ;
				this_item->succ = hud.free_item;
				hud.free_item = this_item;
			}
			else
				pred = this_item;
		}
		if (item == NULL)
		{
			if (!pred)
				*lists[loop] = next_items;
			else
				pred->succ = next_items;
		}
		pred = NULL;
		next_items = NULL;
	}
}

// FUNCTION: 0x52d520
void hud_draw_items(int draw_all)
{
	HUD_ITEM **lists[2];
	int loop;

	lists[0] = &hud.graphic_list;
	lists[1] = &hud.text_list;
	for (loop = 0; loop < 2; loop++)
	{
		HUD_ITEM *item = *lists[loop];

		while (item)
		{
			if (draw_all || item->draw_always)
				hud_draw_item(item);
			item = item->succ;
		}
	}
}

/* source uncertain: the order of the locals was searched */
// FUNCTION: 0x52d580
void hud_draw_item(HUD_ITEM *item)
{
	float fade_time;
	int number;
	int alpha;
	float time_length;
	float left;
	float angle;
	float x_scale;
	float time_left;
	float width;
	float x;
	float height;
	RGB_COLOUR colour;
	float inverse_time_length;
	float time_elapsed;
	float y;
	float y_scale;
	float elapsed;
	float time;

	time = item->time;
	time_length = item->time_length;
	time_elapsed = time_length - time;
	time_left = time;
	inverse_time_length = 1.0f / time_length;
	elapsed = time_elapsed * inverse_time_length;
	left = time * inverse_time_length;
	fade_time = 0.1f;
	colour = item->colour;
	if (item->flashing)
	{
		float_to_int(time * 10.0f, &number);
		if (number % 2)
			colour = item->flash_colour1;
		else
			colour = item->flash_colour2;
	}
	if (time_elapsed <= fade_time && item->fade_in)
	{
		float_to_int(item->colour.a * (time_elapsed / fade_time), &alpha);
		colour.a = alpha;
	}
	else if (time_left <= fade_time && item->fade_out)
	{
		float_to_int(item->colour.a * (time_left / fade_time), &alpha);
		colour.a = alpha;
	}
	y_scale = 0.0f;
	x_scale = 0.0f;
	if (item->scaling)
	{
		if (item->scale->flags & HUD_SCALE_X)
			x_scale = item->scale->x_change * elapsed + item->scale->x;
		if (item->scale->flags & HUD_SCALE_Y)
			y_scale = item->scale->y_change * elapsed + item->scale->y;
	}
	angle = 0.0f;
	if (item->rotating)
		angle = item->angle_change * elapsed + item->angle;
	if (item->sound_effect)
	{
		play_application_ingame_2d_sound_effect(item->sound_effect);
		item->sound_effect = 0;
	}
	if (item->speech)
	{
		play_application_ingame_speech(item->speech, item->always_speak);
		item->speech = 0;
	}
	x = item->x;
	y = item->y;
	if (item->moving)
	{
		if (item->x_offset)
			x += left * item->x_offset;
		if (item->y_offset)
			y = item->y + left * item->y_offset;
	}
	if (item->is_graphic)
	{
		if (item->has_background)
			hud_draw_box(x, y, item->graphic->virtual_height, item->graphic->virtual_width, item->justification);
		hud_draw_formatted_texture_graphic(x, y, angle, item->scale->flags, x_scale, y_scale, item->justification, item->graphic, &colour, item->widescreen);
	}
	if (item->is_text)
	{
		if (item->has_background)
		{
			set_font_type(item->text->font);
			width = get_font_string_length(item->text->text);
			height = get_font_height();
			hud_draw_box(x, y, height, width, item->justification);
		}
		hud_draw_formatted_text(x, y, item->text->text, item->text->font, item->text->render_mode, item->justification, colour, item->scaling,
			MAX(x_scale, y_scale), item->rotating, angle);
	}
}

// FUNCTION: 0x52d860
void hud_draw_formatted_text(float x, float y, wchar_t *text, int font, int render_mode, int justification, RGB_COLOUR colour, unsigned char scaling,
	float scale, unsigned char rotating, float angle)
{
	float x_scale = hud_x_scale;
	float y_scale = hud_y_scaling;
	float text_x;
	float text_y;
	float draw_x;
	float draw_y;

	set_font_type(font);
	set_font_colour(colour);
	text_x = x * x_scale + 0.5f;
	text_y = y * y_scale + 0.5f;
	draw_x = text_x;
	draw_y = text_y;
	switch (justification)
	{
		case HUD_JUSTIFICATION_BOTTOM_CENTRE:
			draw_x = text_x - get_font_string_length(text) * 0.5f;
			draw_y = text_y - get_font_height();
			break;
		case HUD_JUSTIFICATION_BOTTOM_LEFT:
			draw_y = text_y - get_font_height();
			break;
		case HUD_JUSTIFICATION_BOTTOM_RIGHT:
			draw_x = text_x - get_font_string_length(text);
			draw_y = text_y - get_font_height();
			break;
		case HUD_JUSTIFICATION_CENTRE:
			draw_x = text_x - get_font_string_length(text) * 0.5f;
			draw_y = text_y - get_font_height() * 0.5f;
			break;
		case HUD_JUSTIFICATION_CENTRE_LEFT:
			draw_x = text_x;
			draw_y = text_y - get_font_height() * 0.5f;
			break;
		case HUD_JUSTIFICATION_CENTRE_RIGHT:
			draw_x = text_x - get_font_string_length(text);
			draw_y = text_y - get_font_height() * 0.5f;
			break;
		case HUD_JUSTIFICATION_TOP_CENTRE:
			draw_x = text_x - get_font_string_length(text) * 0.5f;
			break;
		case HUD_JUSTIFICATION_TOP_LEFT:
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT:
			draw_x = text_x - get_font_string_length(text);
			break;
		default:
#line 3570 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("hud_draw_formatted_text (): Invalid hud justification type");
			break;
	}
	if (rotating && scaling)
		draw_rotated_scaled_text(text, draw_x, draw_y, render_mode, text_x, text_y, angle, text_x, text_y, scale);
	else if (rotating)
		draw_rotated_text(text, draw_x, draw_y, render_mode, text_x, text_y, angle);
	else if (scaling)
		draw_scaled_text(text, draw_x, draw_y, render_mode, text_x, text_y, scale);
	else
		draw_text(text, draw_x, draw_y, render_mode);
}

// FUNCTION: 0x52da60
void set_show_hud_flag(int show)
{
	hud.show = show;
}

// FUNCTION: 0x52da70
int get_show_hud_flag(void)
{
	return hud.show;
}

// FUNCTION: 0x52da80
void set_show_hud_player_flag(int player, int show)
{
	hud.show_player[player] = show;
}

// FUNCTION: 0x52da90
void set_current_hud_layout(int player)
{
	set_hud_items_layout(get_hud_layout(hud.split_screen, hud.widescreen, player));
}

// FUNCTION: 0x52dac0
void set_hud_gameplay_function_ptr(void (*function)(ENTITY *car, int player))
{
	hud.gameplay_function = function;
}

// FUNCTION: 0x52dad0
void set_hud_viewport(float x1, float y1, float x2, float y2)
{
	float draw_x1;
	float draw_x2;
	float draw_y1;
	float draw_y2;

	draw_x1 = x1 * hud_x_scale;
	draw_y1 = y1 * hud_y_scaling;
	draw_x2 = x2 * hud_x_scale + 0.5f;
	draw_y2 = y2 * hud_y_scaling + 0.5f;
	set_ui_viewport(draw_x1, draw_y1, draw_x2, draw_y2);
}

// FUNCTION: 0x52db30
void set_hud_rear_view_mirror_state(int mirror_enabled)
{
	hud.mirror_enabled = mirror_enabled;
}

// FUNCTION: 0x52db40
void set_hud_speed_units(int speed_units)
{
	switch (speed_units)
	{
		case SPEED_UNITS_KPH:
			hud.speed_function = overlay_metres_per_second_to_kilometres_per_hour;
			hud.speed_units_text = 0x2b0;
			break;
		case SPEED_UNITS_MPH:
			hud.speed_function = overlay_metres_per_second_to_miles_per_hour;
			hud.speed_units_text = 0x2b5;
			break;
		default:
#line 3712 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Unknown speed units type in driver profile");
			break;
	}
	hud.speed_units = speed_units;
}

// FUNCTION: 0x52dbc0
float get_hud_x_scale(void)
{
	return hud_x_scale;
}

// FUNCTION: 0x52dbd0
float get_hud_y_scale(void)
{
	return hud_y_scaling;
}

// FUNCTION: 0x52dbe0
int get_hud_widescreen_flag(void)
{
	return hud.widescreen;
}

// FUNCTION: 0x52dbf0
void set_hud_super_start_text(int player, int text)
{
	hud.super_start_text[player] = text;
}

// FUNCTION: 0x52dc10
void update_hud_super_start_text(int player)
{
	int text = hud.super_start_text[player];

	if (text > 0)
	{
		hud_show_message(get_text(text));
		switch (text)
		{
			case 0x32f:
			case 0x330:
			case 0x331:
			case 0x332:
				break;
			default:
#line 3810 "\fr3\source\overlay\hud.c"
				set_error_location(__FILE__, __LINE__, 0);
				error_printf("Unhandled super start type");
				break;
		}
	}
	hud.super_start_text[player] = 0;
}

// FUNCTION: 0x52dc80
void get_hud_rev_counter_graphic_out_car(HUD_GRAPHIC **graphic, float *maximum_rpm, float rpm)
{
	if (rpm <= 4000.0f)
	{
		*graphic = &hud_main_rev_counter_4000_graphic;
		*maximum_rpm = 4000.0f;
	}
	else if (rpm <= 6000.0f)
	{
		*graphic = &hud_rev_out_car_6000_graphic;
		*maximum_rpm = 6000.0f;
	}
	else if (rpm <= 7000.0f)
	{
		*graphic = &hud_rev_7000_texture_graphic;
		*maximum_rpm = 7000.0f;
	}
	else if (rpm <= 8000.0f)
	{
		*graphic = &hud_rev_8000_graphic;
		*maximum_rpm = 8000.0f;
	}
	else if (rpm <= 9000.0f)
	{
		*graphic = &hud_rev_dial_9000_rpm_texture_graphic;
		*maximum_rpm = 9000.0f;
	}
	else
	{
		*graphic = &hud_rev_10000_graphic;
		*maximum_rpm = 10000.0f;
	}
}

// FUNCTION: 0x52dd40
void get_hud_rev_counter_graphic_in_car(HUD_GRAPHIC **graphic, float *maximum_rpm, float rpm)
{
	if (rpm <= 4000.0f)
	{
		*graphic = &hud_in_car_rev_4000_graphic;
		*maximum_rpm = 4000.0f;
	}
	else if (rpm <= 6000.0f)
	{
		*graphic = &hud_in_car_rev_6000_graphic;
		*maximum_rpm = 6000.0f;
	}
	else if (rpm <= 7000.0f)
	{
		*graphic = &hud_in_car_rev_7000_graphic;
		*maximum_rpm = 7000.0f;
	}
	else if (rpm <= 8000.0f)
	{
		*graphic = &hud_rev_in_car_8000_graphic;
		*maximum_rpm = 8000.0f;
	}
	else if (rpm <= 9000.0f)
	{
		*graphic = &hud_in_car_rev_9000_graphic;
		*maximum_rpm = 9000.0f;
	}
	else
	{
		*graphic = &hud_in_car_rev_10000_graphic;
		*maximum_rpm = 10000.0f;
	}
}

// FUNCTION: 0x52de00
void get_hud_speedo_graphic(HUD_GRAPHIC **graphic, float *maximum_speed, CAR_DATABASE *car)
{
	int index = -1;
	float maximum = 0.0f;
	int top_speed;
	int loop;

	if (hud.speed_units == SPEED_UNITS_MPH)
	{
		top_speed = (int)(car->top_speed + 5.0f);
		for (loop = 0; loop < NUMBER_OF_HUD_SPEEDOS; loop++)
		{
			if (top_speed <= hud_speedos[loop].mph)
			{
				index = loop;
				maximum = (float)hud_speedos[loop].mph;
				break;
			}
		}
	}
	else if (hud.speed_units == SPEED_UNITS_KPH)
	{
		top_speed = (int)((car->top_speed + 5.0f) * KILOMETRES_PER_MILE);
		for (loop = 0; loop < NUMBER_OF_HUD_SPEEDOS; loop++)
		{
			if (top_speed <= hud_speedos[loop].kph)
			{
				index = loop;
				maximum = (float)hud_speedos[loop].kph;
				break;
			}
		}
	}
	else
	{
#line 3961 "\fr3\source\overlay\hud.c"
		set_error_location(__FILE__, __LINE__, 0);
		error_printf("Speed units are not set to a valid value %d", hud.speed_units);
	}
	*graphic = &hud_speedo_graphics[index];
	*maximum_speed = maximum;
}

// FUNCTION: 0x52df00
HUD_GRAPHIC *get_hud_boost_bit_graphic(void)
{
	return &hud_boost_bits_graphic;
}

// FUNCTION: 0x52df10
HUD_GRAPHIC *get_hud_lap_panel_graphic(void)
{
	return &hud_laps_panel_graphic;
}

// FUNCTION: 0x52df20
HUD_GRAPHIC *get_hud_start_graphics(void)
{
	return hud_start_graphics;
}

// FUNCTION: 0x52df30
HUD_GRAPHIC *get_hud_clip_panel_graphic(void)
{
	return &hud_clip_graphic;
}

// FUNCTION: 0x52df40
HUD_GRAPHIC *get_hud_time_panel_graphic(void)
{
	return &hud_time_panel_graphic;
}

// FUNCTION: 0x52df50
HUD_GRAPHIC *get_hud_boost_panel_graphic(void)
{
	return &hud_boost_panel_graphic;
}

// FUNCTION: 0x52df60
HUD_GRAPHIC *get_hud_boost_panel2_graphic(void)
{
	return &hud_boost_panel_2_graphic;
}

// FUNCTION: 0x52df70
HUD_GRAPHIC *get_hud_bonus_panel_graphic(void)
{
	return &hud_bonus_background_graphic;
}

// FUNCTION: 0x52df80
HUD_GRAPHIC *get_hud_timer_panel_graphic(void)
{
	return &hud_timer_background_texture_graphic;
}

// FUNCTION: 0x52df90
HUD_GRAPHIC *get_hud_target_panel_graphic(void)
{
	return &hud_target_background_texture_graphic;
}

// FUNCTION: 0x52dfa0
HUD_GRAPHIC *get_hud_power_over_graphic(void)
{
	return &hud_panel_power_over_texture_graphic;
}

// FUNCTION: 0x52dfb0
HUD_GRAPHIC *get_hud_position_panel_graphic(void)
{
	return &hud_position_panel_graphic;
}

// FUNCTION: 0x52dfc0
HUD_GRAPHIC *get_hud_colour_panel_graphic(void)
{
	return &hud_message_background_graphic;
}

// FUNCTION: 0x52dfd0
HUD_GRAPHIC *get_hud_bonus_graphic(int type)
{
	return &hud_bonus_graphics[type];
}

// FUNCTION: 0x52dff0
void increment_array_index_circular(int num_items, int *index)
{
	(*index)++;
	if (*index >= num_items)
		*index = 0;
}

// FUNCTION: 0x52e010
void get_formatted_time_from_float_seconds(float time, wchar_t *buffer)
{
	int ms;
	int seconds;
	int minutes;
	int negative = 0;

	if (time < 0.0f)
		negative = 1;
	time = (float)fabs(time);
	ms = (int)(time * 100.0f);
	minutes = ms / 6000;
	ms -= minutes * 6000;
	seconds = ms / 100;
	ms -= seconds * 100;
	if (negative)
		safe_swprintf(buffer, 32, L"-%02d:%02d.%02d", minutes, seconds, ms);
	else
		safe_swprintf(buffer, 32, L"%02d:%02d.%02d", minutes, seconds, ms);
}

// FUNCTION: 0x52e0e0
void get_time_components_from_float_seconds(float time, int *result_minutes, int *result_seconds, int *result_ms)
{
	int ms;
	int seconds;
	int minutes;

	ms = (int)(time * 100.0f);
	minutes = ms / 6000;
	ms -= minutes * 6000;
	seconds = ms / 100;
	ms -= seconds * 100;
	*result_ms = ms;
	*result_seconds = seconds;
	*result_minutes = minutes;
}

// FUNCTION: 0x52e170
float overlay_metres_per_second_to_kilometres_per_hour(float mps)
{
	return mps * SECONDS_PER_HOUR * KILOMETRES_PER_METRE;
}

// FUNCTION: 0x52e190
float overlay_metres_per_second_to_miles_per_hour(float mps)
{
	return mps * SECONDS_PER_HOUR * MILES_PER_METRE;
}

// FUNCTION: 0x52e1e0
void hud_draw_formatted_texture_graphic(float x, float y, float angle, int scale_flags, float x_scale, float y_scale, int justification,
	HUD_GRAPHIC *graphic, RGB_COLOUR *colour, int widescreen)
{
	float centre_x = x * hud_x_scale + 0.5f;
	float centre_y = y * hud_y_scaling + 0.5f;
	float width = graphic->width;
	float half_width = graphic->half_width;
	float height = graphic->height;
	float half_height = graphic->half_height;
	float x2;
	float x1;
	float y1;
	float y2;

	if (scale_flags & HUD_SCALE_X)
	{
		width *= x_scale;
		half_width *= x_scale;
	}
	if (scale_flags & HUD_SCALE_Y)
	{
		height *= y_scale;
		half_height *= y_scale;
	}
	if (hud.widescreen && widescreen)
	{
		width *= hud_x_multiplier;
		half_width *= hud_x_multiplier;
	}
	x1 = 0.0f;
	y1 = 0.0f;
	x2 = 0.0f;
	y2 = 0.0f;
	switch (justification)
	{
		case HUD_JUSTIFICATION_BOTTOM_CENTRE:
			x1 = centre_x - half_width;
			y1 = centre_y - height;
			x2 = centre_x + half_width;
			y2 = centre_y;
			break;
		case HUD_JUSTIFICATION_BOTTOM_LEFT:
			x1 = centre_x;
			y1 = centre_y - height;
			x2 = centre_x + width;
			y2 = centre_y;
			break;
		case HUD_JUSTIFICATION_BOTTOM_RIGHT:
			x1 = centre_x - width;
			y1 = centre_y - height;
			x2 = centre_x;
			y2 = centre_y;
			break;
		case HUD_JUSTIFICATION_CENTRE:
			x1 = centre_x - half_width;
			y1 = centre_y - half_height;
			x2 = centre_x + half_width;
			y2 = centre_y + half_height;
			break;
		case HUD_JUSTIFICATION_CENTRE_LEFT:
			x1 = centre_x;
			y1 = centre_y - half_height;
			x2 = centre_x + width;
			y2 = centre_y + half_height;
			break;
		case HUD_JUSTIFICATION_CENTRE_RIGHT:
			x1 = centre_x - width;
			y1 = centre_y - half_height;
			x2 = centre_x;
			y2 = centre_y + half_height;
			break;
		case HUD_JUSTIFICATION_TOP_CENTRE:
			x1 = centre_x - half_width;
			y1 = centre_y;
			x2 = centre_x + half_width;
			y2 = centre_y + height;
			break;
		case HUD_JUSTIFICATION_TOP_LEFT:
			x1 = centre_x;
			y1 = centre_y;
			x2 = centre_x + width;
			y2 = centre_y + height;
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT:
			x1 = centre_x - width;
			y1 = centre_y;
			x2 = centre_x;
			y2 = centre_y + height;
			break;
		case HUD_JUSTIFICATION_TOP_LEFT_MIRRORED:
			x1 = centre_x + width;
			y1 = centre_y;
			x2 = centre_x;
			y2 = centre_y + height;
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT_MIRRORED:
			x1 = centre_x;
			y1 = centre_y;
			x2 = centre_x - width;
			y2 = centre_y + height;
			break;
		default:
#line 4444 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("hud_draw_formatted_texture_graphic (): Invalid hud justification type");
			break;
	}
	if (angle > 0.0f)
		draw_texture_graphic_rotated(x1, y1, x2, y2, centre_x, centre_y, angle, hud_aspect, graphic->graphic, *colour);
	else
		draw_texture_graphic(x1, y1, x2, y2, graphic->graphic, *colour);
}

/* source uncertain: the order of the locals was searched */
// FUNCTION: 0x52e510
void hud_draw_needle(float x, float y, float value, float maximum_value, float start_angle, float angle_range, HUD_GRAPHIC *graphic)
{
	float centre_x;
	float centre_y;
	float x1;
	float x2;
	float y2;
	float height;
	float half_width;
	float angle;
	float y1;

	angle = value * angle_range / maximum_value + start_angle;
	angle = CLAMP(angle, start_angle, start_angle + angle_range);
	angle *= PI;
	centre_x = x * hud_x_scale + 0.5f;
	centre_y = y * hud_y_scaling + 0.5f;
	half_width = graphic->half_width;
	height = graphic->height;
	x1 = centre_x - half_width;
	y1 = centre_y;
	x2 = centre_x + half_width;
	y2 = centre_y + height;
	draw_texture_graphic_rotated(x1, y1, x2, y2, centre_x, centre_y, angle, hud_aspect, graphic->graphic, hud_col_white);
}

// FUNCTION: 0x52e610
int hud_draw_wrong_way(float x, float y, ENTITY *car_en, HUD_GRAPHIC *graphic)
{
	VECTOR tangent;
	int result = 0;
	CAR_ENTITY *raw = car_en->data;
	int current_vertex = raw->current_vertex;
	float new_interpolant;
	float prev_interpolant;
	float half_track_width;
	float car_offset;
	float current_interpolant;

	car_offset = get_car_offset_from_centre_line(car_en);
	half_track_width = do_not_use_externd_ai_track->widths[current_vertex] * 0.5f;

	car_offset = (float)fabs(car_offset);
	car_offset -= half_track_width;
	if (car_offset < 25.0f)
	{
		current_interpolant = ((CAR_ENTITY *)car_en->data)->interpolant;
		prev_interpolant = ((CAR_ENTITY *)car_en->data)->previous_interpolant;
		new_interpolant = current_interpolant + prev_interpolant;
		if ((float)fabs(current_interpolant - prev_interpolant) < 0.1f)
			new_interpolant *= 0.5f;
		while (new_interpolant > 1.0f)
			new_interpolant -= 1.0f;
		current_vertex = calc_current_vertex(new_interpolant, current_vertex);
		get_tangent_on_centre_line_at_param(new_interpolant, current_vertex, &tangent);
		if (vector_xyz_dot_product_function(&tangent, &((CAR_ENTITY *)car_en->data)->viewpoint.zv) < -0.2)
		{
			hud_draw_formatted_texture_graphic(x, y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE, graphic, &hud_col_white_semi_transparent, 1);
			result = 1;
		}
	}
	return result;
}

// FUNCTION: 0x52e720
void hud_draw_track_map(ENTITY *car_en)
{
	if (get_driver_profile_track_map_enabled())
		draw_track_map_overlay(car_en);
}

/* source uncertain: the order of the locals was searched */
// FUNCTION: 0x52e740
void hud_draw_power_bar(float x, float y, float power, int justification, RGB_COLOUR colour, HUD_GRAPHIC *graphics, int index)
{
	UI_VIEWPORT save_vp;
	float width;
	float x1;
	float y2;
	float y1;
	float x2;
	float total_width;
	float height;

	if (power <= 0.0f)
		return;
	memcpy(&save_vp, &ui_viewport, sizeof(save_vp));
	width = power * hud_one_over_screen_scale_x * graphics->width;
	height = hud_one_over_y_scale * graphics->height;
	x1 = 0.0f;
	x2 = 0.0f;
	y1 = 0.0f;
	y2 = 0.0f;
	switch (justification)
	{
		case HUD_JUSTIFICATION_TOP_LEFT:
			x1 = x;
			y1 = y;
			x2 = x + width;
			y2 = y + height;
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT:
			total_width = hud_one_over_screen_scale_x * graphics->width;
			if (hud.widescreen)
				total_width *= hud_x_multiplier;
			x1 = x - total_width;
			y1 = y;
			x2 = x1 + width;
			y2 = y + height;
			break;
		default:
#line 4846 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Illegal hud justification type for power bar");
			break;
	}
	set_hud_viewport(x1, y1, x2, y2);
	hud_draw_formatted_texture_graphic(x, y, 0.0f, 0, 0.0f, 0.0f, justification, &graphics[index], &colour, 0);
	set_ui_viewport(save_vp.x1, save_vp.y1, save_vp.x2, save_vp.y2);
}

/* source uncertain: the clamped width is never used, only its compares are left in the code */
// FUNCTION: 0x52e8c0
void hud_draw_filled_graphic(float x, float y, float value, HUD_GRAPHIC *empty_graphic, HUD_GRAPHIC *full_graphic)
{
	UI_VIEWPORT save_vp;
	float width;

	hud_draw_formatted_texture_graphic(x, y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT, empty_graphic, &hud_col_white, 1);
	if (value <= 0.0f)
		return;
	memcpy(&save_vp, &ui_viewport, sizeof(save_vp));
	width = value * full_graphic->width;
	if (width > 0.0f)
		width = CLAMP(width, 1.0f, full_graphic->width);
	set_hud_viewport(x, value * hud_one_over_y_scale * full_graphic->height + y, hud_one_over_screen_scale_x * full_graphic->width + x,
		hud_one_over_y_scale * full_graphic->height + y);
	hud_draw_formatted_texture_graphic(x, y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_TOP_LEFT, full_graphic, &hud_col_white, 1);
	set_ui_viewport(save_vp.x1, save_vp.y1, save_vp.x2, save_vp.y2);
}

// FUNCTION: 0x52e9d0
void hud_draw_gear(float x, float y, int gear)
{
	wchar_t buffer[16];

	if (gear > 0)
		safe_swprintf(buffer, 16, L"D%d", gear);
	else if (gear == 0)
		safe_wcscpy(buffer, 16, L"DN");
	else if (gear == -1)
		safe_wcscpy(buffer, 16, L"DR");
	else
		buffer[0] = 0;
	add_hud_text_item(x, y, buffer, &hud_col_light_blue, 1, 0, HUD_JUSTIFICATION_CENTRE, 1);
}

// FUNCTION: 0x52ea80
void hud_draw_box(float x, float y, float height, float width, int justification)
{
	float x1 = 0.0f;
	float y1 = 0.0f;
	float x2 = 0.0f;
	float y2 = 0.0f;

	switch (justification)
	{
		case HUD_JUSTIFICATION_BOTTOM_CENTRE:
		case HUD_JUSTIFICATION_BOTTOM_LEFT:
		case HUD_JUSTIFICATION_BOTTOM_RIGHT:
		case HUD_JUSTIFICATION_CENTRE:
		case HUD_JUSTIFICATION_CENTRE_LEFT:
		case HUD_JUSTIFICATION_CENTRE_RIGHT:
		case HUD_JUSTIFICATION_TOP_CENTRE:
		case HUD_JUSTIFICATION_TOP_LEFT:
			break;
		case HUD_JUSTIFICATION_TOP_RIGHT:
			x1 = x - width - 5.0f;
			y1 = y - 5.0f;
			x2 = x + 5.0f;
			y2 = y + height + 5.0f;
			break;
		case HUD_JUSTIFICATION_TOP_LEFT_MIRRORED:
		case HUD_JUSTIFICATION_TOP_RIGHT_MIRRORED:
			break;
		default:
#line 5009 "\fr3\source\overlay\hud.c"
			set_error_location(__FILE__, __LINE__, 0);
			error_printf("Invalid hud justification type %d");
			break;
	}
	hud_draw_filled_box(x1, y1, x2, y2, hud_col_black);
}

// FUNCTION: 0x52eb30
void hud_draw_filled_box(float x1, float y1, float x2, float y2, RGB_COLOUR colour)
{
	int left;
	int top;
	int right;
	int bottom;

	float_to_int(x1 * hud_x_scale + 0.5f, &left);
	float_to_int(y1 * hud_y_scaling + 0.5f, &top);
	float_to_int(x2 * hud_x_scale + 0.5f, &right);
	float_to_int(y2 * hud_y_scaling + 0.5f, &bottom);
	fill_rectangle(left, top, right, bottom, colour);
}

/* source uncertain: the clamps written out with a local each, and the order of the locals, were searched */
// FUNCTION: 0x52ebd0
void hud_draw_car_tricks(CAR_MODEL *car_model, float drift_x, float drift_y, float air_x, float air_y, float wheel_spin_x, float wheel_spin_y)
{
	float air_value;
	int font;
	float icon_size;
	wchar_t buffer[64];
	float icon_offset;
	RGB_COLOUR *colour;
	HUD_GRAPHIC *panel_graphic;
	int race_state;
	float drift_value;
	float wheel_spin_value;

	icon_size = 32.0f;
	race_state = get_gameflow_race_state();
	panel_graphic = get_hud_timer_panel_graphic();
	if (race_state != 3)
		return;
	font = get_font_type();
	set_font_type(2);
	if (((CAR_ENTITY *)car_model->physics->en->data)->control_type == 5)
	{
		colour = &overlay_colour_gold;
		if (car_model->slide_fast && car_model->physics->on_ground == 1)
		{
			if (car_model->drift.current >= 50.0f)
			{
				car_model->show_drift = 1;
				hud_draw_formatted_texture_graphic(drift_x, drift_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, panel_graphic,
					&hud_col_black_semi_transparent, 0);
				hud_draw_formatted_texture_graphic(drift_x - icon_size * 0.5f, drift_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, &hud_slide_icon_texture,
					&hud_col_icon_grey, 1);
				if (get_driver_profile_speed_units() == SPEED_UNITS_KPH)
					safe_swprintf(buffer, 64, L"%0.0f%s", car_model->drift.current, get_text(TEXT_METRES));
				else
					safe_swprintf(buffer, 64, L"%0.0f%s", car_model->drift.current * METRES_TO_FEET, get_text(TEXT_FEET));
				add_hud_text_item(drift_x + icon_size * 0.5f, drift_y + 1.0f, buffer, colour, 2, 0, HUD_JUSTIFICATION_CENTRE_LEFT, 0);
			}
			car_model->drift.current += car_model->speed * game_delta_time;
			if (car_model->drift.current < 0.0f)
				drift_value = 0.0f;
			else
				drift_value = car_model->drift.current > 999.0f ? 999.0f : car_model->drift.current;
			car_model->drift.current = drift_value;
			car_model->drift.last = car_model->drift.current;
			car_model->drift.timer = 3.0f;
		}
		else
		{
			car_model->drift.timer -= game_delta_time;
			if (car_model->drift.timer < 2.0f)
			{
				car_model->show_drift = 0;
				car_model->drift.current = 0.0f;
				colour = &hud_col_white;
			}
			if (car_model->drift.last >= 50.0f)
			{
				if (car_model->drift.last > car_model->drift.best)
				{
					car_model->drift.best = car_model->drift.last;
					set_driver_profile_best_drifting_distance(car_model->drift.best);
				}
				if (car_model->drift.timer > 0.0f)
				{
					hud_draw_formatted_texture_graphic(drift_x, drift_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, panel_graphic,
						&hud_col_black_semi_transparent, 0);
					hud_draw_formatted_texture_graphic(drift_x - icon_size * 0.5f, drift_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT,
						&hud_slide_icon_texture, &hud_col_icon_grey, 1);
					if (get_driver_profile_speed_units() == SPEED_UNITS_KPH)
						safe_swprintf(buffer, 64, L"%0.0f%s (%0.0f%s)", car_model->drift.last, get_text(TEXT_METRES), car_model->drift.best, get_text(TEXT_METRES));
					else
						safe_swprintf(buffer, 64, L"%0.0f%s (%0.0f%s)", car_model->drift.last * METRES_TO_FEET, get_text(TEXT_FEET),
							car_model->drift.best * METRES_TO_FEET, get_text(TEXT_FEET));
					add_hud_text_item(drift_x + icon_size * 0.5f, drift_y + 1.0f, buffer, colour, 2, 0, HUD_JUSTIFICATION_CENTRE_LEFT, 0);
				}
			}
		}
		colour = &overlay_colour_gold;
		if (check_powered_wheels_have_traction(car_model) == 2)
		{
			if (car_model->air.current >= 10.0f)
			{
				car_model->show_air = 1;
				hud_draw_formatted_texture_graphic(air_x, air_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, panel_graphic,
					&hud_col_black_semi_transparent, 0);
				hud_draw_formatted_texture_graphic(air_x - icon_size * 0.5f, air_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, &hud_icon_air_graphic,
					&hud_col_icon_grey, 1);
				if (get_driver_profile_speed_units() == SPEED_UNITS_KPH)
					safe_swprintf(buffer, 64, L"%0.0f%s", car_model->air.current, get_text(TEXT_METRES));
				else
					safe_swprintf(buffer, 64, L"%0.0f%s", car_model->air.current * METRES_TO_FEET, get_text(TEXT_FEET));
				add_hud_text_item(air_x + icon_size * 0.5f, air_y + 1.0f, buffer, colour, 2, 0, HUD_JUSTIFICATION_CENTRE_LEFT, 0);
			}
			car_model->air.current += (float)fabs(vector_xyz_dot_product_function(car_model->physics->velocity,
				&car_model->physics->attitude->zv)) * game_delta_time;
			if (car_model->air.current < 0.0f)
				air_value = 0.0f;
			else
				air_value = car_model->air.current > 999.0f ? 999.0f : car_model->air.current;
			car_model->air.current = air_value;
			car_model->air.last = car_model->air.current;
			car_model->air.timer = 3.0f;
		}
		else
		{
			car_model->air.timer -= game_delta_time;
			if (car_model->air.timer < 2.0f)
			{
				car_model->show_air = 0;
				car_model->air.current = 0.0f;
				colour = &hud_col_white;
			}
			if (car_model->air.last >= 10.0f)
			{
				if (car_model->air.last > car_model->air.best)
				{
					car_model->air.best = car_model->air.last;
					set_driver_profile_best_air_distance(car_model->air.best);
				}
				if (car_model->air.timer > 0.0f)
				{
					hud_draw_formatted_texture_graphic(air_x, air_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, panel_graphic,
						&hud_col_black_semi_transparent, 0);
					hud_draw_formatted_texture_graphic(air_x - icon_size * 0.5f, air_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT,
						&hud_icon_air_graphic, &hud_col_icon_grey, 1);
					if (get_driver_profile_speed_units() == SPEED_UNITS_KPH)
						safe_swprintf(buffer, 64, L"%0.0f%s (%0.0f%s)", car_model->air.last, get_text(TEXT_METRES), car_model->air.best, get_text(TEXT_METRES));
					else
						safe_swprintf(buffer, 64, L"%0.0f%s (%0.0f%s)", car_model->air.last * METRES_TO_FEET, get_text(TEXT_FEET),
							car_model->air.best * METRES_TO_FEET, get_text(TEXT_FEET));
					add_hud_text_item(air_x + icon_size * 0.5f, air_y + 1.0f, buffer, colour, 2, 0, HUD_JUSTIFICATION_CENTRE_LEFT, 0);
				}
			}
		}
		colour = &overlay_colour_gold;
		if (!get_car_model_traction_control_enabled(car_model))
		{
			if (!car_model->slide_fast && car_model->accelerator_position > 0.25f && check_powered_wheels_have_traction(car_model) == 1
				&& car_model->gear <= 2 && car_model->physics->on_ground == 1)
			{
				if (car_model->wheel_spin.current >= 1.0f)
				{
					car_model->show_wheel_spin = 1;
					hud_draw_formatted_texture_graphic(wheel_spin_x, wheel_spin_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, panel_graphic,
						&hud_col_black_semi_transparent, 0);
					icon_offset = icon_size * 0.5f;
					hud_draw_formatted_texture_graphic(wheel_spin_x - icon_offset, wheel_spin_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT,
						&overlay_wheelspin_graphic, &hud_col_icon_grey, 1);
					safe_swprintf(buffer, 64, L"%0.1f%s", car_model->wheel_spin.current, get_text(TEXT_SECONDS));
					add_hud_text_item(wheel_spin_x + icon_offset, wheel_spin_y + 1.0f, buffer, colour, 2, 0, HUD_JUSTIFICATION_CENTRE_LEFT, 0);
				}
				car_model->wheel_spin.current += game_delta_time;
				if (car_model->wheel_spin.current < 0.0f)
					wheel_spin_value = 0.0f;
				else
					wheel_spin_value = car_model->wheel_spin.current > 99.0f ? 99.0f : car_model->wheel_spin.current;
				car_model->wheel_spin.current = wheel_spin_value;
				car_model->wheel_spin.last = car_model->wheel_spin.current;
				car_model->wheel_spin.timer = 3.0f;
			}
			else
			{
				car_model->wheel_spin.timer -= game_delta_time;
				if (car_model->wheel_spin.timer < 2.0f)
				{
					car_model->show_wheel_spin = 0;
					car_model->wheel_spin.current = 0.0f;
					colour = &hud_col_white;
				}
				if (car_model->wheel_spin.last >= 1.0f)
				{
					if (car_model->wheel_spin.last > car_model->wheel_spin.best)
					{
						car_model->wheel_spin.best = car_model->wheel_spin.last;
						set_driver_profile_best_wheel_spin_time(car_model->wheel_spin.best);
					}
					if (car_model->wheel_spin.timer > 0.0f)
					{
						hud_draw_formatted_texture_graphic(wheel_spin_x, wheel_spin_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT, panel_graphic,
							&hud_col_black_semi_transparent, 0);
						icon_offset = icon_size * 0.5f;
						hud_draw_formatted_texture_graphic(wheel_spin_x - icon_offset, wheel_spin_y, 0.0f, 0, 0.0f, 0.0f, HUD_JUSTIFICATION_CENTRE_LEFT,
							&overlay_wheelspin_graphic, &hud_col_icon_grey, 1);
						safe_swprintf(buffer, 64, L"%0.1f%s (%0.1f%s)", car_model->wheel_spin.last, get_text(TEXT_SECONDS), car_model->wheel_spin.best,
							get_text(TEXT_SECONDS));
						add_hud_text_item(wheel_spin_x + icon_offset, wheel_spin_y + 1.0f, buffer, colour, 2, 0, HUD_JUSTIFICATION_CENTRE_LEFT, 0);
					}
				}
			}
		}
	}
	set_font_type(font);
}

// FUNCTION: 0x52f590
void hud_stub_52f590(void)
{
}

// FUNCTION: 0x52f5a0
void hud_stub_52f5a0(void)
{
}
